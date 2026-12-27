# Custo Robot for Pixel II

An experimental, unofficial Linux ARM64 recompilation port of the US GameCube release of Custom Robo (GXCE01), tested on the GKD Pixel II with ZyperOS, and also on the Anbernic RG28XX running [muOS](https://muos.dev/). The port translates the executable from a local, user-supplied disc on first launch and uses Gekko Recomp and Starlet for graphics, audio and input.

**Upstream credits:** [Producdevity / Gekko Recomp](https://github.com/Producdevity/gekko-recomp) and [Starlet](https://github.com/Producdevity/starlet) provide the core recompiler and runtime. Development and handheld testing guidance comes from [SBC Handheld Development Skill](https://github.com/Producdevity/sbc-handheld-development-skill).

**Bring your own US GameCube disc image.** This repository is source only. It distributes no copyrighted game assets, game binaries, generated game code, discs, saves, or screenshots. Build the ARM64 host executable yourself. The new local translation uses a distinct v2 cache and does not overwrite the old version.

## Quick start (own disc image)

On an ARM64 Linux development computer, install Git, Python 3, CMake, Ninja, a C/C++ compiler, SDL2 and GLES development packages (Debian/Ubuntu example: `sudo apt install git python3 cmake ninja-build build-essential libsdl2-dev libgles2-mesa-dev`). In a fresh clone of the repository run:

    python3 tools/setup_port.py --disc ~/games/custom-robo.iso --output ~/robo-port --device gkd-pixel2

On an x86-64 Linux/WSL2 computer, install an AArch64 cross compiler and a matching target SDL2/GLES development sysroot, then append `--arm64-prefix /path/to/target/development/prefix` (or `--toolchain /path/to/toolchain.cmake`). The shipped toolchain expects `include/SDL2`, `include/GLES3` and `lib/aarch64-linux-gnu` in that prefix. Already built the matching host runtime? Add `--runtime /path/to/custom-robo-starlet`. The script fetches only pinned open-source dependencies and the three checksum-verified open replacement font/notice files; use `--fonts /path/to/local/sys` if you already have those files. `--check` validates your inputs without building or copying.

Copy the **contents of the new staging directory** `~/robo-port` to your games SD partition root. ZyperOS uses `Roms/Ports/Custom Robo.sh` and `Roms/Ports/custom-robo-starlet/`. For muOS use `--device rg28xx`: the launcher is under `ROMS/PORTS/` and data under root `ports/custom-robo-starlet/`. For PaperPlane use `--device rg28xx --layout paperplane` (both under `Roms/PORTS/`). Generic targets use a `Ports/` folder: copy its contents to your configured Ports location, keeping the launcher and payload together. Only GKD/ZyperOS stages the existing guarded RK3326 performance profile; other layouts use stock clock settings. Open **Custom Robo**, choose your options and Play. Your own USA GXCE01 revision 0 raw ISO is checked before building; first launch generates a local translation cache. Existing outputs are refused; back up installed games and saves before replacing them. Keep staged files and game data private.

## December 25 hardware follow-up

The RG28XX/muOS port was also tested; the detailed four-robot measurements below were collected on the GKD Pixel II, not the RG28XX. The RG28XX test is not a claim of identical performance or complete-game compatibility.

The installed half-EFB build remains the recommended tested profile on the GKD Pixel II. A fresh approximately 30.4-second four-robot Versus 2-on-2 run measured **97.83% actual game-clock speed and 29.03 mean unique presented FPS** (six five-second windows, lowest 27.2 FPS). This is a measured average, not a guaranteed 98%/28 FPS minimum.

We trialled the newer [Gekko FIFO and draw-done changes](https://github.com/Producdevity/gekko-recomp/commit/6e81142569a530707de38079bfac38932438d4fc) on the same hardware and half-EFB profile:

| Runtime | Game-clock speed | Mean unique presented FPS | Lowest sampled FPS |
| --- | ---: | ---: | ---: |
| Retained installed runtime | **97.83%** | **29.03** | 27.2 |
| FIFO-only candidate | 97.53% | 28.97 | 27.2 |
| Full candidate with draw-done regression correction | 95.27% | 27.60 | 23.2 |

All runs used an isolated scratch save, the same four-bot route, 320×240 EFB, and supported stock CPU/DMC performance settings. AI/encounter state differed slightly, so the numbers do not establish a reliable speed gain. The new candidates were not deployed; the prior build and its published dependency pins are retained. See [PERFORMANCE.md](PERFORMANCE.md) for conditions and earlier benchmarks.

## December 24 upstream update

The updated runtime uses the latest tested Gekko Recomp and Starlet snapshots recorded in [dependencies.json](dependencies.json), plus this port's two combined compatibility patches. Notable upstream work includes single-precision register and memory improvements in the AArch64 translator, reduced call/interrupt overhead, retrace and queue handling, indexed vertex decoding and cheaper draw submission, shader caching, and EFB copy changes. The game keeps the established controls, font loading, AX audio handling and VI/scene pacing hooks. This update does not replace the original game's logic.

Real four-bot hardware benchmark results from a matched route:

| Runtime/profile | Game-clock speed | Unique presented FPS |
| --- | ---: | ---: |
| Previous installed runtime, warmed native | 48.27% | 10.04 |
| Upstream update, warmed native | 63.84% | 19.24 |
| Upstream update, half-EFB + supported stock clocks | **97.01%** | **29.30** |

All four measured routes exited normally. The best profile met both 98% game-clock and 28 FPS in 2/4 complete combat windows; it did not sustain the target throughout. Read the measurement conditions and caveats in [PERFORMANCE.md](PERFORMANCE.md). Native input/device smoke is still recommended before treating this as a finished release. The half setting softens the image including the HUD, unlike the earlier mixed-resolution renderer.

## Build

Requires Git, Python 3, CMake, Ninja, C/C++ compiler, SDL2 and GLES development packages for the target. Use Linux ARM64 directly or a Linux cross-compilation workstation with the matching ARM64 SDL2/GLES development sysroot.

    python3 tools/prepare.py
    cmake -S . -B build-arm64 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=cmake/arm64-linux-gnu.cmake
    cmake --build build-arm64 --target custom-robo-starlet -j4

For native ARM64, omit the toolchain option. The prepare tool fetches the pinned open-source dependencies and applies only the two combined 20261224 source patches. Previous patch history is accessible in earlier commits, but it is not applied to this build. No game files are fetched or needed to build the host runtime.

## Stage a fresh direct-ISO port

Use a new staging directory first. Copy the executable, the generic Ports launcher, and replacement fonts:

    mkdir -p stage/Ports/custom-robo-starlet/bin
    install -m 755 build-arm64/custom-robo-starlet stage/Ports/custom-robo-starlet/bin/
    install -m 755 'ports/Custom Robo.sh' 'stage/Ports/Custom Robo.sh'
    python3 tools/fetch_fonts.py stage/Ports/custom-robo-starlet/sys

The font helper downloads the two openly licensed replacement IPL fonts and their notice from the pinned Dolphin source revision. It does not fetch a Nintendo IPL. You can also obtain them from your own Dolphin installation. See [NOTICES.md](NOTICES.md).

Copy the staged port onto the handheld's Ports folder. Place your own US ISO at Ports/custom-robo-starlet/game.iso. If you already have a Custom Robo Ports entry, do not overwrite it or change its data directory without first preserving that version. The generic direct-ISO launcher uses a separate cache-upstream-v2 directory and does not consume any old compiled cache. Where SD space is tight, the runtime can use an isolated RAM cache for that boot, while keeping settings on the card. First launch translates the executable locally and shaders may need warming.

The launcher opens the settings menu and seeds half-EFB 320x240, shadows on, frame skip and fast transforms on. Native 640x480 remains selectable. FPS and speed overlay toggles remain optional. Supported stock CPU and memory-frequency settings are applied only if the firmware exposes the exact advertised values; the prior settings are restored on exit or at the thermal threshold. Never disable system thermal protection or overclock the handheld to run this port.

The actual tested existing ZyperOS extracted-disc-tree upgrade launcher, which uses the existing local companion and original preparation command, is preserved under [ports/zyperos-existing-tree](ports/zyperos-existing-tree/README.md). Its exact version-specific paths and installation checks are for the known previous private installation, not a public ROM/package download or a generic installer.

## Controls and settings

- D-pad moves and navigates menus on the Pixel II.
- A, B, X, and Y use their printed labels; the top shoulder buttons send GameCube L/R and R2 sends Z.
- START sends GameCube Start. START + SELECT together exits the port. FUNCTION remains available for ZyperOS.
- On the startup screen choose Play to save options and launch; select a resolution of native 640x480 or half-EFB 320x240. The latter trades image sharpness for performance. The old mixed-world and Auto resolution steps are not in this build.
- Show FPS counts new presented images once, and Show Speed measures actual guest update rate.
- Frame skip caps new draws at approximately 30 FPS while maintaining original game timing where performance permits. The underlying guest still receives its original video fields. Non-passing sections remain possible.

## Tests

Native game-free pacing and retrace tests use synthetic clocks:

    mkdir -p build-test
    c++ -std=c++17 -Isrc tests/retrace.cpp -o build-test/test-retrace
    c++ -std=c++17 -Isrc tests/pacing.cpp -o build-test/test-pacing
    build-test/test-retrace
    build-test/test-pacing
    python3 tools/audit_source.py

The two game-free tests passed in the December 24 build. The four-bot hardware test used a scratch copy of the early card and a matching timer/scene, not the player's saves. When comparing benchmarks, record both original match-clock speed and unique rendered FPS, and keep all game-derived captures/caches local.

## Credits and license

- [Producdevity / Gekko Recomp](https://github.com/Producdevity/gekko-recomp), [Starlet](https://github.com/Producdevity/starlet), and their contributors for building the core recompiler/device/runtime and graphics/audio/input layer.
- [Producdevity / SBC handheld development skill](https://github.com/Producdevity/sbc-handheld-development-skill) for handheld profiling and packaging guidance.
- [ZyperOS](https://github.com/tarikbc/ZyperOS), [PortMaster](https://github.com/PortsMaster/PortMaster-New), SDL2, Mesa/Panfrost and Khronos OpenGL ES for the target operating environment.
- [Dolphin](https://github.com/dolphin-emu/dolphin) contributors and Google for the separately fetched replacement fonts; Zstandard contributors for compressed disc reading.
- NOISE and StudioFAKE developed the original GameCube game, published by Nintendo. The game, its assets, trademarks, and translated copies of its executable are not licensed by this independent source project.
- Pixel II testers for hardware/control/audio/gameplay reports.

Port source and patches are licensed under GPL-3.0-only. See [LICENSE](LICENSE) and [NOTICES.md](NOTICES.md) for dependency and attribution details.
