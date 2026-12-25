#!/bin/bash
# Android APK 构建（无 NDK 路线）：
#   zig 编 aarch64 对象（glibc 头）-> 链接自制 bionic stub（libc.so/libm.so/libdl.so，
#   无 GLIBC 版本符号，运行时由 Android 真库满足）+ 静态 libc++
#   -> aapt2 打包 manifest+assets -> zip 加 .so -> zipalign -> apksigner 调试签名
# 着色器：构建时把 engine.cpp 拷贝 sed 成 GLSL ES 3.00（#version 300 es + precision），
#   仓库源码不动。17 个着色器均为现代风格（in/out/texture()/textureSize/gl_VertexID），
#   GLES3 均支持；glPointSize 等 GLES 没有的函数在 main_android.cpp 给空函数兜底。
# 工具链（零预算，下载约 47MB zig + 61MB build-tools + 63MB platform + apt JRE）：
#   ZIG=~/.toolchain/zig-linux-x86_64-0.13.0/zig
#   BUILD_TOOLS=~/.toolchain/android-14  ANDROID_JAR=~/.toolchain/android-34/android.jar
# 产物: android/shuttleforge-cut.apk（arm64-v8a，含 140MB assets，首次启动解压到内部存储）
set -e
cd "$(dirname "$0")/.."   # engine/
ZIG=${ZIG:-$HOME/.toolchain/zig-linux-x86_64-0.13.0/zig}
BUILD_TOOLS=${BUILD_TOOLS:-$HOME/.toolchain/android-14}
ANDROID_JAR=${ANDROID_JAR:-$HOME/.toolchain/android-34/android.jar}
for t in "$ZIG" "$BUILD_TOOLS/aapt2" "$BUILD_TOOLS/zipalign" "$ANDROID_JAR"; do
  [ -e "$t" ] || { echo "缺工具: $t（见脚本头注释下载地址）" >&2; exit 1; }
done
command -v java >/dev/null || { echo "缺 java: apt-get install -y openjdk-17-jre-headless" >&2; exit 1; }
B=android/build
mkdir -p "$B/obj" "$B/stubs" "$B/apk_assets" "$B/lib/arm64-v8a"
# 1) 着色器 ES 化拷贝（不改仓库 engine.cpp）
sed 's/#version 330 core/#version 300 es\\nprecision highp float;\\nprecision highp int;/g' \
  src/engine.cpp > "$B/engine_gles.cpp"
echo "shader version lines: $(grep -c 'version 300 es' "$B/engine_gles.cpp")"
# 2) 编对象
OBJS=""
for f in android/main_android.cpp android/bionic_compat.cpp "$B/engine_gles.cpp" \
         src/gl.cpp src/scripting.cpp src/net.cpp src/audio.cpp \
         src/shuttleforge/math.cpp src/shuttleforge/rng.cpp src/shuttleforge/time.cpp; do
  o="$B/obj/$(basename "$f" .cpp).o"
  echo "CC $f"
  "$ZIG" c++ -target aarch64-linux-gnu -std=c++17 -O2 -fPIC -I src -c "$f" -o "$o"
  OBJS="$OBJS $o"
done
# 3) bionic stub 库（只有 SONAME，符号运行时由真 libc.so/libm.so/libdl.so 提供）
echo 'void __shuttleforge-cut_stub(void){}' > "$B/stub.c"
for lib in libc libm libdl; do
  "$ZIG" cc -target aarch64-linux-gnu -shared -nostdlib \
    -Wl,-soname,$lib.so -o "$B/stubs/$lib.so" "$B/stub.c"
done
# 4) 链接 libshuttleforge-cut.so（静态 libc++，DT_NEEDED=libc.so/libm.so/libdl.so）
# 注意：不能用 -lc++/-lc，zig 驱动会偷偷链它的 glibc stub（带 GLIBC 版本符号，
# bionic 加载不了）。改为直接链 zig 缓存里的 libc++.a/libc++abi.a/libcompiler_rt.a
# + 显式 stub 文件路径，并 -nostdlib++ 关掉驱动的默认 C++ 库。
echo 'int main(){return 0;}' > "$B/warmup.cpp"
"$ZIG" c++ -target aarch64-linux-gnu -o "$B/warmup" "$B/warmup.cpp" -lc++ 2>/dev/null || true
CXXA=$(find "$HOME/.cache/zig" -name "libc++.a" | head -1)
ABIA=$(find "$HOME/.cache/zig" -name "libc++abi.a" | head -1)
RTA=$(find "$HOME/.cache/zig" -name "libcompiler_rt.a" | head -1)
echo "libc++=$CXXA abi=$ABIA rt=$RTA"
"$ZIG" c++ -target aarch64-linux-gnu -shared -nostdlib -nostdlib++ \
  -Wl,-soname,libshuttleforge-cut.so -Wl,--no-as-needed \
  -o "$B/lib/arm64-v8a/libshuttleforge-cut.so" $OBJS \
  "$CXXA" "$ABIA" "$RTA" \
  "$B/stubs/libc.so" "$B/stubs/libm.so" "$B/stubs/libdl.so"
"$ZIG" objcopy --strip-all "$B/lib/arm64-v8a/libshuttleforge-cut.so" || true
echo "== DT_NEEDED =="
readelf -d "$B/lib/arm64-v8a/libshuttleforge-cut.so" | grep -E "NEEDED|SONAME" || true
echo "== GLIBC 版本符号残留检查（应为空） =="
nm -D -u "$B/lib/arm64-v8a/libshuttleforge-cut.so" 2>/dev/null | grep GLIBC || echo "(none)"
echo "== 未定义符号（应全是 bionic 常规导出） =="
nm -D -u "$B/lib/arm64-v8a/libshuttleforge-cut.so" 2>/dev/null | head -80 || true
ls -la "$B/lib/arm64-v8a/libshuttleforge-cut.so"
# 5) assets 清单 + aapt2 打包（assets/ 树原样进 APK，首启解压）
find assets -type f | sort > "$B/apk_assets/assets_list.txt"
ln -sfn "$(pwd)/assets" "$B/apk_assets/assets"
"$BUILD_TOOLS/aapt2" link -o "$B/unsigned.apk" \
  -I "$ANDROID_JAR" --manifest android/AndroidManifest.xml \
  -A "$B/apk_assets" --min-sdk-version 24 --target-sdk-version 34
# 6) 加 .so（stored 不压缩，extractNativeLibs 解压加载）+ 对齐
(cd "$B" && zip -q -0 unsigned.apk lib/arm64-v8a/libshuttleforge-cut.so)
"$BUILD_TOOLS/zipalign" -f -p 4 "$B/unsigned.apk" "$B/aligned.apk"
# 7) 调试签名（keystore 不存在则生成，密码 android，勿用于正式发布）
if [ ! -f "$B/debug.keystore" ]; then
  keytool -genkeypair -keystore "$B/debug.keystore" -storepass android \
    -keypass android -alias androiddebugkey -keyalg RSA -keysize 2048 \
    -validity 10000 -dname "CN=Android Debug,O=ShuttleforgeCut,C=CN" >/dev/null 2>&1
fi
java -jar "$BUILD_TOOLS/lib/apksigner.jar" sign \
  --ks "$B/debug.keystore" --ks-pass pass:android --key-pass pass:android \
  --out android/shuttleforge-cut.apk "$B/aligned.apk"
java -jar "$BUILD_TOOLS/lib/apksigner.jar" verify --verbose android/shuttleforge-cut.apk | head -8
"$BUILD_TOOLS/aapt2" dump badging android/shuttleforge-cut.apk | head -6
ls -la android/shuttleforge-cut.apk
sha256sum android/shuttleforge-cut.apk
