#!/bin/bash
# BeachLoop 原生 macOS Metal 应用 -- 双击本脚本自动编译打包并打开。
# 只用系统自带 swiftc（Xcode / Command Line Tools），无网络、无第三方依赖。
set -u
cd "$(dirname "$0")" || exit 1

fail() {
  echo ""
  echo "构建失败：$1"
  echo "错误信息保留在上面，请截图发回。"
  echo "按任意键关闭窗口…"
  read -n 1 -s
  exit 1
}

echo "== BeachLoop 原生 Metal 构建 =="

if ! command -v xcrun >/dev/null 2>&1; then
  fail "找不到 xcrun，请先安装 Xcode 或 Command Line Tools（终端运行 xcode-select --install）"
fi
SWIFTC="$(xcrun --find swiftc 2>/dev/null)"
if [ -z "$SWIFTC" ] || [ ! -x "$SWIFTC" ]; then
  fail "找不到 swiftc，请先安装 Xcode 或 Command Line Tools（终端运行 xcode-select --install）"
fi
echo "swiftc: $SWIFTC"
"$SWIFTC" --version || fail "swiftc 无法运行"

APP="BeachLoop.app"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" || fail "无法创建 $APP 目录"
cp Info.plist "$APP/Contents/Info.plist" || fail "复制 Info.plist 失败"
cp Sources/Shader.metal "$APP/Contents/Resources/Shader.metal" || fail "复制 Shader.metal 失败"

echo "编译 Swift + Metal 应用（-O 优化，arm64，macOS 13+）…"
"$SWIFTC" -O \
  -target arm64-apple-macosx13.0 \
  Sources/main.swift \
  -o "$APP/Contents/MacOS/BeachLoop" \
  -framework AppKit \
  -framework Metal \
  -framework MetalKit \
  -framework AVFoundation \
  -framework CoreVideo \
  || fail "swiftc 编译失败（见上方错误）"

# 本机 ad-hoc 签名，避免 Gatekeeper 拦本地构建的应用（失败不致命）。
codesign --force --deep --sign - "$APP" 2>/dev/null \
  && echo "ad-hoc 签名完成" \
  || echo "提示：ad-hoc 签名未成功，如打开被拦请右键 BeachLoop.app 选择打开"

echo "构建完成：$APP，正在打开…"
open "$APP" || fail "打开 $APP 失败，请手动双击 BeachLoop.app"

echo "已打开。按键：Esc 退出 / 空格暂停 / R 录制一圈 / Q 画质 / H 隐藏界面 / F 全屏"
echo "本窗口可以关了。"
