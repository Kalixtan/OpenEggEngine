<p align="center">
  <img src="pics/opengg-logo.svg" alt="OpenEgg" width="600">
</p>

# OpenEgg

OpenEgg is a human written reimplementation of the engine behind *Sound Shapes* (Internaly refered to as 'GameEngine3').
It runs the game natively on Linux and Windows using your own game files.
The project builds on more than five years of research into the original engine.

## Screenshots

| Gameplay | Level editor |
| --- | --- |
| ![Title screen](pics/title.png) | ![Level editor](pics/editor.png) |
| ![Gameplay](pics/gameplay.png) | ![Hills n' Spills](pics/level-hills.png) |
| ![Spiral Staircase](pics/level-spiral.png) | ![Hypoglacia](pics/level-ice.png) |

## Playing

1. Download a build from the [releases page](https://github.com/Kalixtan/OpenEggEngine/releases).
2. Place your own `game_data.psarc` beside the executable. You can also add an
   update archive or use extracted `game_data/` and update folders.
3. Run `OpenEgg` on Linux or `OpenEgg.exe` on Windows.

See [CONTROLS.txt](CONTROLS.txt) for keyboard controls. Other Sound Shapes ports
are separate projects; official OpenEgg builds are on the releases page above.

## Extra features

- Optional post-process anti-aliasing and custom GLSL frame shaders.
- Keyboard-to-controller mapping, alongside physical controller support.
- Configurable community server and desktop account sign-in.
- An optional developer keyboard mode.
- An experimental [FSA and BCI viewer](tools/fsa/README.md) for browsing graphics packages.

Language, display and shader options are in `OpenEgg.ini`. You can also change
`os_id` to select the platform-specific paths used by the game scripts. Only
PS3 is officially supported: it's the version used for our reverse engineering
and compatibility testing. Other platform settings are experimental.

## Compatibility

The game is fully playable, and OpenEgg aims to match the retail PS3 engine,
including its scripts and assets. Parity is close in the areas tested, but not
every level, object or edge case has been verified. See
[MISSING_FUNCTIONS.md](MISSING_FUNCTIONS.md) and [TODO.md](TODO.md) for known
differences and remaining checks.

If you see or hear a bug, please [open an issue](https://github.com/Kalixtan/OpenEggEngine/issues)
with your platform, game version, reproduction steps and any error messages.

## Game content and rights

The screenshots show artwork from *Sound Shapes*. This repository does not
include playable game assets, retail scripts, disc images, firmware or
extracted game code. OpenEgg needs game data supplied by the user; keep those
files out of Git.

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

## Contributing

Contributions are welcome! Open an issue to discuss a change, or fork the
repository and submit a pull request. Please describe what you changed and how
you tested it.

We do not accept AI-generated pull requests.
