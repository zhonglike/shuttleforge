#!/bin/zsh
cd "$(dirname "$0")"
echo "Shuttleforge-cut-1224bC building..."
PYINC=$(python3-config --includes 2>/dev/null)
PYLIB=$(python3-config --ldflags --embed 2>/dev/null)
if [ -n "$PYINC" ] && [ "$SHUTTLEFORGE_CUT_PYTHON" = "1" ]; then PYDEF=-DSHUTTLEFORGE_CUT_PYTHON; else PYDEF=""; PYLIB=""; echo "C++ only build (Python mod layer off; SHUTTLEFORGE_CUT_PYTHON=1 to enable)"; fi
clang++ -std=c++17 -O2 $PYDEF $PYINC -o "Shuttleforge Cut" \
  src/main_mac.mm src/engine.cpp src/gl.cpp src/scripting.cpp src/net.cpp src/audio.cpp \
  src/shuttleforge/math.cpp src/shuttleforge/rng.cpp src/shuttleforge/time.cpp \
  -framework Cocoa -framework OpenGL -framework AudioToolbox $PYLIB
if [ $? -ne 0 ]; then echo "Build FAILED"; read -k 1 "?press any key"; exit 1; fi
# 打包 .app:更新时整包替换这个文件夹
APP="Shuttleforge Cut.app"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp "Shuttleforge Cut" "$APP/Contents/MacOS/"
cp -R assets "$APP/Contents/Resources/"
cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>Shuttleforge Cut</string>
<key>CFBundleExecutable</key><string>Shuttleforge Cut</string>
<key>CFBundleIdentifier</key><string>tech.zhonglike.shuttleforge-cut</string>
<key>CFBundleVersion</key><string>0.2.0</string>
<key>CFBundleShortVersionString</key><string>0.2.0</string>
<key>NSMicrophoneUsageDescription</key><string>Walkie-talkie voice chat</string>
</dict></plist>
PLIST
echo "Build OK: $APP launching..."
open "$APP"
