# OpenEgg

> **Alpha-02: very early public test build.** OpenEgg is incomplete, may have
> bugs, and full game playability has not been established.

OpenEgg is an early, independent reimplementation of GameEngine3, the engine used by *Sound Shapes*. The long-term goal is native playability with user-supplied retail scripts and assets.

See [missing native functions](MISSING_FUNCTIONS.md) for the current audit list.

## Game content and rights

This repository contains no game assets, retail scripts, disc images, firmware,
or extracted game code. OpenEgg needs game data supplied by the user; keep it
out of Git.

*Sound Shapes* was developed by Queasy Games and published by Sony Computer
Entertainment ([PlayStation listing](https://store.playstation.com/en-gb/product/EP9000-CUSA00040_00-SOUNDSHAPES00000)).
Thanks to the original developers and artists.
All rights to the game, GameEngine3, and related marks remain with their owners.
OpenEgg is unofficial, unaffiliated, and does not claim rights to that material.
Third-party middleware licenses are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
This software is based in part on the work of the FreeType Team.

## Build

Requires CMake 3.16+, a C compiler, C++17, SDL2, GLEW, OpenGL, libpng, zlib, and libcurl.
Other dependencies are in `vendor/`.

On Debian or Ubuntu:

```sh
sudo apt install build-essential cmake pkg-config libsdl2-dev libglew-dev \
  libgl1-mesa-dev libpng-dev zlib1g-dev libcurl4-openssl-dev libsecret-1-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The executable is `build/OpenEgg`.
For a source build, copy `OpenEgg.ini.example` to `build/OpenEgg.ini`.
Optional post-process anti-aliasing can be enabled in `OpenEgg.ini`.
See [CONTROLS.txt](CONTROLS.txt) for keyboard controls. With `dev_keyboard = true`,
F1 opens or closes the original scripted console when present in the game data.

Place your own `game_data.psarc` and optional update archive beside the executable.
Extracted `game_data/` and update folders can be used instead.
No game files are included.

The Linux build needs SDL2, GLEW, OpenGL, libpng, libcurl, and zlib runtime
libraries. Remembered logins also need libsecret and a desktop keyring.

### Windows cross-build from Linux

Install MinGW-w64 and vcpkg, then install the static dependencies:

```sh
"$VCPKG_ROOT/vcpkg" install --triplet x64-mingw-static sdl2 glew curl libpng zlib
cmake -S . -B build-windows -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
  -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
  -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
  -DVCPKG_TARGET_TRIPLET=x64-mingw-static
cmake --build build-windows -j
```

Set `VCPKG_ROOT` to your vcpkg directory first. The executable is
`build-windows/OpenEgg.exe`; copy `OpenEgg.ini.example` beside it as
`OpenEgg.ini`.

## Online sign-in

Set `server_url` in `OpenEgg.ini`. OpenEgg can create or sign in to a
replacement-server account without PSN or RPCN. Its sign-in form appears when
online access is first requested. “Remember me” uses the desktop keyring on
Linux and Credential Manager on Windows. If secure storage is unavailable,
credentials are not saved.

## Development status

No stable release is available. See [TODO.md](TODO.md) for open work.

## Project layout

Runtime code is under `src/`; third-party dependencies are under `vendor/`.
Tools for inspecting FSA and BCI files are in [tools/fsa](tools/fsa/README.md).

## Contributing

Keep game data, firmware, saves, and build output out of Git. Include licenses
for any new third-party code.
