#!/usr/bin/env bash
# Build the 100-game Classic Lab as a sub-1MB 64-bit Windows executable.
# Requires podman and the local image "localhost/oop-win" (Ubuntu + mingw-w64).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

IMAGE="${WIN_BUILD_IMAGE:-localhost/oop-win}"

rm -rf win/raylib-src
cp -a rl-trim/src win/raylib-src
find win/raylib-src -maxdepth 1 -name '*.o' -delete
rm -f win/raylib-src/libraylib.a

# The games load no external assets: every texture, sprite, font and sound is
# generated at runtime. Turn off every decoder raylib would otherwise carry.
python3 - <<'PY'
import re
p = 'win/raylib-src/config.h'
s = open(p).read()
for name in [
    'SUPPORT_FILEFORMAT_BMP', 'SUPPORT_FILEFORMAT_GIF', 'SUPPORT_FILEFORMAT_QOI',
    'SUPPORT_FILEFORMAT_DDS', 'SUPPORT_FILEFORMAT_PNG',
    'SUPPORT_FILEFORMAT_TTF', 'SUPPORT_FILEFORMAT_FNT',
    'SUPPORT_FILEFORMAT_OBJ', 'SUPPORT_FILEFORMAT_MTL', 'SUPPORT_FILEFORMAT_IQM',
    'SUPPORT_FILEFORMAT_GLTF', 'SUPPORT_FILEFORMAT_VOX', 'SUPPORT_FILEFORMAT_M3D',
    'SUPPORT_MESH_GENERATION', 'SUPPORT_GPU_SKINNING',
    'SUPPORT_FILEFORMAT_WAV', 'SUPPORT_FILEFORMAT_OGG', 'SUPPORT_FILEFORMAT_MP3',
    'SUPPORT_FILEFORMAT_QOA', 'SUPPORT_FILEFORMAT_XM', 'SUPPORT_FILEFORMAT_MOD',
    'SUPPORT_CAMERA_SYSTEM', 'SUPPORT_GESTURES_SYSTEM', 'SUPPORT_MOUSE_GESTURES',
    'SUPPORT_COMPRESSION_API', 'SUPPORT_AUTOMATION_EVENTS', 'SUPPORT_CLIPBOARD_IMAGE',
    'SUPPORT_SCREEN_CAPTURE', 'SUPPORT_IMAGE_EXPORT', 'SUPPORT_IMAGE_GENERATION',
]:
    s, n = re.subn(r'(#define\s+' + name + r'\s+)1', r'\g<1>0', s)
    if n == 0:
        raise SystemExit(f'config flag not found: {name}')
open(p, 'w').write(s)
PY

podman run --rm --userns=keep-id \
  -v "$ROOT:/w/classics:Z" \
  -w /w/classics/win/raylib-src \
  "$IMAGE" \
  make -j4 PLATFORM=PLATFORM_DESKTOP_WIN32 PLATFORM_OS=WINDOWS \
       RAYLIB_LIBTYPE=STATIC RAYLIB_BUILD_MODE=RELEASE RAYLIB_RELEASE_PATH=. \
       CC=x86_64-w64-mingw32-gcc AR=x86_64-w64-mingw32-ar \
       CUSTOM_CFLAGS="-Oz -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -fno-unwind-tables"

podman run --rm --userns=keep-id \
  -v "$ROOT:/w/classics:Z" \
  -w /w/classics \
  "$IMAGE" \
  bash -c '
    x86_64-w64-mingw32-gcc -std=c11 -Oz -fzero-initialized-in-bss \
      -ffunction-sections -fno-asynchronous-unwind-tables -fno-unwind-tables \
      -fno-stack-protector -fno-ident -fmerge-all-constants \
      -DPLATFORM_DESKTOP_WIN32 -Iwin/raylib-src -Isrc \
      src/core.c src/audio.c src/core3d.c src/main.c src/kits/*.c src/games/*.c \
      -o win/classics.exe \
      -Wl,--gc-sections -Wl,--build-id=none -mwindows \
      win/raylib-src/libraylib.a \
      -lopengl32 -lgdi32 -lwinmm -lshcore -lshell32 -luser32 -lkernel32 \
      -static-libgcc -static
    x86_64-w64-mingw32-strip -s win/classics.exe
  '

size=$(stat -c %s win/classics.exe)
printf 'win/classics.exe: %s bytes\n' "$size"
if [ "$size" -ge 1000000 ]; then
  echo "ERROR: over 1,000,000 bytes" >&2
  exit 1
fi
