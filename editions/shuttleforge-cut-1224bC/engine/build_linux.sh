#!/bin/bash
set -e
cd "$(dirname "$0")"
PYINC=$(python3-config --includes 2>/dev/null)
PYLIB=$(python3-config --ldflags --embed 2>/dev/null)
if [ -n "$PYINC" ] && [ "$SHUTTLEFORGE_CUT_PYTHON" = "1" ]; then PYDEF=-DSHUTTLEFORGE_CUT_PYTHON; else PYDEF=""; PYLIB=""; fi
g++ -std=c++17 -O2 $PYDEF $PYINC -o shuttleforge-cut src/main_linux.cpp src/engine.cpp src/gl.cpp \
  src/scripting.cpp src/net.cpp src/audio.cpp \
  src/shuttleforge/math.cpp src/shuttleforge/rng.cpp src/shuttleforge/time.cpp \
  -lX11 /usr/lib/x86_64-linux-gnu/libGL.so.1 $PYLIB
g++ -std=c++17 -O2 -o shuttleforge-cut-server src/server_main.cpp src/net.cpp
