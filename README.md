# Custo Robot for Pixel II

An experimental single-player Linux port of the US GameCube release of Custom Robo (`GXCE01`), tested on the GKD Pixel II with ZyperOS. The port translates the executable from your own disc image on first launch and uses Starlet for graphics, audio, and input. [gc-recomp](https://github.com/Producdevity/gc-recomp) · [Starlet](https://github.com/Producdevity/starlet)

**Bring your own US GameCube ISO.** This GitHub project distributes source, patches, build tools, and tests. Build the ARM64 host executable before copying the port to your card. The Starlet frontend reads the game's executable from your disc on first launch and writes the translation to a separate local `.gcbe` cache.

## Distribution

The earlier static port compiles generated game code from `gen/` into its desktop and handheld binaries. Keep those binaries and any packages that include them local. Publish this Starlet project as source only, with [LICENSE](LICENSE) and [NOTICES.md](NOTICES.md). Keep disc images, extracted files, generated code, translation caches, saves, and game screenshots out of this repository and its release attachments.

## What’s been tested

- **Pixel II.** Boot, screen orientation, audio, and the exit shortcut were tested on the handheld.
- **Police station.** The 640×480 replay measured **59.4 game updates per second** and **29.7 FPS**. The port skips alternate drawings in that room.
- **Versus → P1 vs CPU.** In the tested arena with the panel and audio active, the combat timer advanced at **58.8 updates per second**, up from **41.7** on the previous build. The follow-up build also skips alternate drawings during cube deployment. It passed the split-screen deployment in **8.2 seconds** and sustained **58.3 combat updates per second** at **29.7 FPS**.

## Build

On 64-bit ARM Linux, install a C and C++ compiler with C++17 support, Git, Python 3, CMake 3.21 or later, Ninja, SDL2 development headers, and OpenGL ES development headers. On Ubuntu the package names are `build-essential git python3 cmake ninja-build libsdl2-dev libgles-dev`.

```sh
python3 tools/prepare.py
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target custom-robo-starlet
```

`prepare.py` fetches the pinned open-source dependencies and applies the port patches in `.deps/`. The build needs no game disc. Use `python3 tools/prepare.py --deps DIRECTORY` and `-DPORT_DEPS=DIRECTORY` to put those checkouts elsewhere.

If you built the initial release, use a fresh dependency directory and a fresh build directory for this update. Pass the same dependency path to `--deps` and `-DPORT_DEPS`.

### Cross-build from x86-64 Linux

Install an `aarch64-linux-gnu` C/C++ toolchain and ARM64 `libsdl2-dev` and `libgles-dev` development packages. Use an ARM64 SDK with a glibc version supported by the handheld. The tested cross-build used Ubuntu 24.04 packages.

```sh
python3 tools/prepare.py
cmake -S . -B build-arm64 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=cmake/arm64-linux-gnu.cmake
cmake --build build-arm64 --target custom-robo-starlet
```

The toolchain defaults to ARM64 libraries in `/usr/lib/aarch64-linux-gnu`. For an extracted ARM64 development prefix, pass `-DPORT_ARM64_PREFIX=/path/to/sdk/usr`. Use `build-arm64/custom-robo-starlet` for the staging steps below.

## Stage the port

Stage in a new directory so you can review the files before copying them to your card.

```sh
mkdir -p stage/Ports/custom-robo-starlet/bin
install -m 755 build/custom-robo-starlet stage/Ports/custom-robo-starlet/bin/
install -m 755 'ports/Custom Robo.sh' 'stage/Ports/Custom Robo.sh'
python3 tools/fetch_fonts.py stage/Ports/custom-robo-starlet/sys
```

The font helper obtains two open replacement IPL fonts and their notice from a pinned Dolphin revision and verifies their checksums. You can also use those files from your own Dolphin `Sys/GC` directory. A Nintendo IPL image is unnecessary. [Font license and provenance](https://github.com/dolphin-emu/dolphin/blob/44f6a703cbf2c49cbb31264126afc28a0debd827/Data/Sys/GC/font-licenses.txt)

Copy the staged contents of `Ports/` into your handheld’s Ports folder. Place your own US ISO at `Ports/custom-robo-starlet/game.iso`. If your card already has a `Custom Robo.sh`, keep it by giving this launcher a distinct filename on the card. Launch the entry from **Ports**. First launch can take longer while the port builds its local cache. Saves, cache, and `last-run.log` live inside `custom-robo-starlet` next to your disc image.

The launcher uses the handheld’s ALSA device. Set `SDL_AUDIODRIVER` before launching to select a different SDL audio device on another Linux system. `CUSTOM_ROBO_ISO` and `PILOT_IPL_FONT_DIR` can point to other local paths. The port presents at most one new frame every two video fields, for a 30 FPS cap. Set `GCRT_STATION_FRAME_SKIP=0` or `GCRT_BATTLE_FRAME_SKIP=0` to compare the extra rendering work and game speed with skipping disabled in that scene.

## Controls

- **D-pad** moves and navigates menus on the Pixel II.
- **A**, **B**, **X**, and **Y** use their printed labels. The top shoulder buttons send GameCube **L** and **R**. **R2** sends **Z**.
- **START** sends GameCube Start. Press **START + SELECT** together to exit the port.
- **FUNCTION** remains available for ZyperOS.

## Checks

Run the timing tests with a native C++17 compiler. They use synthetic clocks and need no disc.

```sh
mkdir -p build-test
c++ -std=c++17 -Isrc tests/retrace.cpp -o build-test/test-retrace
c++ -std=c++17 -Isrc tests/pacing.cpp -o build-test/test-pacing
build-test/test-retrace
build-test/test-pacing
python3 tools/audit_source.py
```

For a game replay, use your own disc and a copy of your own save. Compare the game update rate and actual presentation rate at the same point in the police station. Enable `GCRT_LOGIC_TRACE=1` for game-update samples. Keep replay output local.

## Credits

- **Producdevity and contributors** built gc-recomp, the GameCube recompiler and runtime, and Starlet, the graphics, audio, input, disc, and memory card layer. Special thanks to Producdevity for recommending this approach and sharing advice on profiling low-powered handhelds and separating game updates from rendering. [gc-recomp](https://github.com/Producdevity/gc-recomp) · [Starlet](https://github.com/Producdevity/starlet) · [SBC handheld development guide](https://github.com/Producdevity/sbc-handheld-development-skill)
- **NOISE and StudioFAKE** developed the original GameCube game, published by **Nintendo**. [GameCube release credits](https://www.mobygames.com/game/18683/custom-robo/releases/) · [Nintendo’s game page](https://www.nintendo.co.jp/ngc/gxcj/index.html)
- **Dolphin contributors and Google** provided the Droid Sans–based replacement IPL fonts used by the local setup helper. [Font notice and license](licenses/Dolphin-fonts.txt)
- **Pixel II testers** reported gameplay issues and checked the controls, display, and audio on the handheld.

## License

Distributed under GPL-3.0-only. See [LICENSE](LICENSE) and [NOTICES.md](NOTICES.md) for upstream revisions, attribution, and dependency notices.
