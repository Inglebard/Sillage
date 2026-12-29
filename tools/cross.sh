#!/bin/bash
# Cross-compile Sillage with Zig: cross.sh aarch64|armhf|x86_64 VERSION
#
# Zig lets us target an old glibc, so one binary runs on every firmware. SDL2 is linked against a
# stub: each firmware ships its own patched SDL2, and that is the one used at run time.
set -euo pipefail
cd "$(dirname "$0")/.."

arch=$1 version=$2
case $arch in
  aarch64) target=aarch64-linux-gnu.2.17   cpu=generic ;;
  armhf)   target=arm-linux-gnueabihf.2.17 cpu=generic+v7a+vfp3+neon ;;
  x86_64)  target=x86_64-linux-gnu.2.17    cpu=x86_64_v2 ;;
  *) echo "unknown architecture: $arch" >&2; exit 1 ;;
esac

dir=build/$arch
inc=$dir/include
mkdir -p "$inc"
zig() { python3 -m ziglang "$@"; }

# Headers only, taken from the build machine (Debian: libsdl2-dev libgles-dev libegl-dev).
for h in SDL2 GLES2 KHR EGL; do cp -R -L "/usr/include/$h" "$inc/"; done
cp tools/SDL_config.h "$inc/SDL2/SDL_config.h"

# Stub library with the SDL functions the game calls.
grep -ohE '\bSDL_[A-Za-z_]+\(' src/*.h src/main.cpp tests/*.h | tr -d '(' | sort -u |
  sed 's/.*/void &(void) {}/' > "$dir/stub.c"
zig cc -target "$target" -shared -w -Wl,-soname,libSDL2-2.0.so.0 "$dir/stub.c" -o "$dir/libSDL2.so"

# -fPIE matters: without it, the linker copies libc variables such as stderr into the program, and
# every libc symbol that Zig's stubs place at the same address follows, which crashes 32-bit ARM.
# _FILE_OFFSET_BITS lets 32-bit builds list directories on every file system.
# EXTRA is for local experiments, such as EXTRA=-DTESTS.
# shellcheck disable=SC2086
zig c++ -target "$target" -mcpu="$cpu" -std=c++20 -O3 -ffast-math -fno-finite-math-only -w -fPIE -pie -D_FILE_OFFSET_BITS=64 \
  "-DSILLAGE_VERSION=\"$version\"" ${EXTRA:-} -Ibuild/gen -I"$inc" src/main.cpp \
  -L"$dir" -lSDL2 -s -o "$dir/sillage.$arch"
echo "built $dir/sillage.$arch"
