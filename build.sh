#!/usr/bin/env bash
# Builds Drygulch. Usage: ./build.sh [win|linux|all]   (needs: git, gcc, python3 -m pip install ziglang pillow)
set -e
cd "$(dirname "$0")"
TARGET=${1:-win}
RL=deps/raylib
SRC="$(ls src/*.c | tr '\n' ' ')"
MODS="rcore rshapes rtextures rtext rmodels raudio utils rglfw"
mkdir -p build deps
[ -d $RL ] || git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git $RL
python3 tools/gen_assets.py
# zig caches objects by source text and cannot see .incbin files: stamp the embedded data so a changed sound or sprite always rebuilds
python3 - > build/res_stamp.h <<'PY'
import hashlib, glob
h = hashlib.sha1()
for f in sorted(glob.glob('res/atlas.png') + glob.glob('res/sfx/*.ogg') + glob.glob('res/loops/*.wav') + glob.glob('res/music/*.ogg')):
    h.update(f.encode()); h.update(open(f, 'rb').read())
print('#define RES_STAMP "%s"' % h.hexdigest())
PY

if [ "$TARGET" = win ] || [ "$TARGET" = all ]; then
  ZCC="python3 -m ziglang cc -target x86_64-windows-gnu"
  if [ ! -f deps/win/libraylib.a ]; then
    mkdir -p deps/win
    for f in $MODS; do $ZCC -O2 -c $RL/src/$f.c -o deps/win/$f.o -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33 -I$RL/src/external/glfw/include -w; done
    python3 -m ziglang ar rcs deps/win/libraylib.a deps/win/*.o
  fi
  $ZCC -O2 -ffast-math -o build/Drygulch.exe $SRC res/app.rc -I$RL/src -Isrc -Ibuild deps/win/libraylib.a \
    -lopengl32 -lgdi32 -lwinmm -lwininet -lshell32 -luser32 -lkernel32 -Wl,--subsystem,windows
  cp build/Drygulch.exe Drygulch.ex_
  echo "built Drygulch.ex_"
fi

if [ "$TARGET" = linux ] || [ "$TARGET" = all ]; then
  if [ ! -f deps/lin/libraylib.a ]; then
    mkdir -p deps/lin
    for f in $MODS; do gcc -O2 -c $RL/src/$f.c -o deps/lin/$f.o -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33 -D_GNU_SOURCE -D_GLFW_X11 -I$RL/src/external/glfw/include -w; done
    ar rcs deps/lin/libraylib.a deps/lin/*.o
  fi
  gcc -O2 -ffast-math -Wall -Wno-unused-function -Wno-format-truncation -o build/drygulch $SRC -I$RL/src -Isrc -Ibuild deps/lin/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11
  echo "built build/drygulch"
fi
