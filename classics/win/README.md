# Classic Lab — Windows build

`win/classics.exe` is the full 100-game arcade for 64-bit Windows.

| | |
|---|---|
| File | `win/classics.exe` |
| Size | **967,168 bytes** (under 1,000,000 B) |
| Format | PE32+ executable, x86-64, GUI subsystem |
| Minimum | Windows 7+ with OpenGL 3.3 |
| Imports | `KERNEL32`, `USER32`, `GDI32`, `WINMM`, `OPENGL32`, `msvcrt` (all system DLLs) |

No installer, no assets, no runtime DLLs: copy the `.exe` and run it.

## How this build stays under 1 MB

- Raylib is built for the **native Win32 backend** (`PLATFORM_DESKTOP_WIN32`), not GLFW.
- `-Oz`, `-ffunction-sections`, `-Wl,--gc-sections`, `-fzero-initialized-in-bss`, LTO off for the game link (LTO moved zero-init arrays into `.data` on PE; off lets them live in `.bss`).
- The Windows raylib config disables every asset loader the games never use: OBJ/MTL/IQM/GLTF/VOX/M3D, TTF/FNT/BDF, WAV/OGG/MP3/QOA/XM/MOD, BMP/GIF/QOI/DDS/PNG, screen capture, image export, camera/gesture systems. All textures, sprites, fonts and sounds are generated at runtime.
- `strip -s` removes symbols and unwind metadata.

## Rebuilding

The build needs a Linux host with `podman` and a mingw-w64 image. The local image used here is `localhost/oop-win` (Ubuntu 24.04 + `gcc-mingw-w64-x86-64`).

```bash
./win/build-win.sh
```

The script copies `rl-trim/src` to `win/raylib-src`, applies the size-trimmed `config.h`, builds `libraylib.a` for Win32, then links `win/classics.exe`.

If the image does not exist:

```bash
podman run --name winbuild -d localhost/oop-linux sleep infinity
podman exec winbuild bash -c \
  'apt-get update && apt-get install -y gcc-mingw-w64-x86-64 binutils-mingw-w64-x86-64 make'
podman commit winbuild localhost/oop-win
podman rm -f winbuild
```

## Notes

- The dev-only `--window-shot` screenshot mode is compiled out on Windows because image export/PNG is disabled; normal play is unaffected.
- `--record-all` still compiles (it uses `_popen`), but needs `ffmpeg.exe` on `PATH`.
- The Linux build remains the canonical 868,504-byte binary.
