# Custo Robot for Pixel II

An experimental, unofficial Linux ARM64 recompilation port of the US GameCube release of Custom Robo (GXCE01), tested on the GKD Pixel II with ZyperOS, and also on the Anbernic RG28XX running [muOS](https://muos.dev/). The port translates the executable from a local, user-supplied disc on first launch and uses Gekko Recomp and Starlet for graphics, audio and input.

**Upstream credits:** [Producdevity / Gekko Recomp](https://github.com/Producdevity/gekko-recomp) and [Starlet](https://github.com/Producdevity/starlet) provide the core recompiler and runtime. Development and handheld testing guidance comes from [SBC Handheld Development Skill](https://github.com/Producdevity/sbc-handheld-development-skill).

**Bring your own US GameCube disc image.** This repository is source only. It distributes no copyrighted game assets, game binaries, generated game code, discs, saves, or screenshots. Build the ARM64 host executable yourself. The new local translation uses a distinct v2 cache and does not overwrite the old version.

## Quick start (own disc image)

On an ARM64 Linux development computer, install Git, Python 3, CMake, Ninja, a C/C++ compiler, SDL2 and GLES development packages (Debian/Ubuntu example: `sudo apt install git python3 cmake ninja-build build-essential libsdl2-dev libgles2-mesa-dev`). In a fresh clone of the repository run:

    python3 tools/setup_port.py --disc ~/games/custom-robo.iso --output ~/robo-port --device gkd-pixel2

On an x86-64 Linux/WSL2 computer, install an AArch64 cross compiler and a matching target SDL2/GLES development sysroot, then append `--arm64-prefix /path/to/target/development/prefix` (or `--toolchain /path/to/toolchain.cmake`). The shipped toolchain expects `include/SDL2`, `include/GLES3` and `lib/aarch64-linux-gnu` in that prefix. Already built the matching host runtime? Add `--runtime /path/to/custom-robo-starlet`. The script fetches only pinned open-source dependencies and the three checksum-verified open replacement font/notice files; use `--fonts /path/to/local/sys` if you already have those files. `--check` validates your inputs without building or copying.

Copy the **contents of the new staging directory** `~/robo-port` to your games SD partition root. ZyperOS uses `Roms/Ports/Custom Robo.sh` and `Roms/Ports/custom-robo-starlet/`. For muOS use `--device rg28xx`: the launcher is under `ROMS/PORTS/` and data under root `ports/custom-robo-starlet/`. For PaperPlane use `--device rg28xx --layout paperplane` (both under `Roms/PORTS/`). Generic targets use a `Ports/` folder: copy its contents to your configured Ports location, keeping the launcher and payload together. Only GKD/ZyperOS stages the existing guarded RK3326 performance profile; other layouts use stock clock settings. Open **Custom Robo**, choose your options and Play. Your own USA GXCE01 revision 0 raw ISO is checked before building; first launch generates a local translation cache. Existing outputs are refused; back up installed games and saves before replacing them. Keep staged files and game data private.

## Current build

Targets a flat 30 FPS while preserving the original match-clock speed where hardware permits. The default half-EFB profile is a performance option that trades image sharpness for speed; native 640x480 remains selectable. The original game's motor commands now drive rumble when SDL and the controller support it. The updated motor handling is timer-free and releases the motor on stop, controller removal, or normal exit.

The port was tested on GKD Pixel II and RG28XX/muOS. Latest cache scheduling was tested on the Pixel II in a real four-robot Versus match and is used by both source variants. The optional checkpoint variant is experimental and the exact fresh public package has not been retested on the RG28XX. See [PERFORMANCE.md](PERFORMANCE.md) for test scope and limitations.

## Build

Requires Git, Python 3, CMake, Ninja, C/C++ compiler, SDL2 and GLES development packages for the target. Use Linux ARM64 directly or a Linux cross-compilation workstation with the matching ARM64 SDL2/GLES development sysroot.

    python3 tools/prepare.py
    cmake -S . -B build-arm64 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=cmake/arm64-linux-gnu.cmake
    cmake --build build-arm64 --target custom-robo-starlet -j4

For native ARM64, omit the toolchain option. The prepare tool fetches the pinned open-source dependencies and applies the pinned port and current renderer source patches. Previous patch history is accessible in earlier commits, but it is not applied to this build. No game files are fetched or needed to build the host runtime.

## Optional ZyperOS save-state build (experimental)

The regular build remains the default and uses ordinary GameCube memory-card saves. The optional build adds hooks for the experimental native-port checkpoint mechanism in compatible ZyperOS firmware. Do not rely on it as your only save. Stock ZyperOS 1.1.3 RC2 lists only Tile World as accepted; you must manually add `Custom Robo.sh` (the exact launcher filename) to the accepted port save-state list `portstates.txt`. Follow the firmware project's documentation, and use compatible firmware with the native port checkpoint SDL ABI and safe-swap support. This repository neither modifies firmware nor includes a firmware package, save states, custom SDL binaries or game files. The exact public build is not guaranteed compatible with every RC2 revision; normal memory-card saves stay separate.

Build locally using your own disc image and a compatible target sysroot:

    python3 tools/setup_port.py --disc ~/games/custom-robo.iso --output ~/robo-zyperos --device gkd-pixel2 --zyperos-saves

Append the same cross-compiler options from Quick start if needed. Or build the separate dependency and output trees manually:

    python3 tools/prepare.py --zyperos-saves
    cmake -S . -B build-zyperos -G Ninja -DCMAKE_BUILD_TYPE=Release -DPORT_ZYPEROS_SAVES=ON -DCMAKE_TOOLCHAIN_FILE=cmake/arm64-linux-gnu.cmake
    cmake --build build-zyperos --target custom-robo-starlet -j4

For manual staging use the resulting `custom-robo-starlet` runtime and copy `ports/Custom Robo ZyperOS.sh` onto the SD card **as** `Roms/Ports/Custom Robo.sh`. Keep ordinary memory-card saves when upgrading. Process checkpoints depend on the exact binary and firmware and may not survive an update; do not load incompatible checkpoints. Use a fresh staging directory and do not overwrite either installation without backing up saves first. The optional launcher skips the separate startup SDL menu only while firmware checkpoint mode is active; it reads existing startup settings. Outside that mode it launches normally.

## Stage a fresh direct-ISO port

Use a new staging directory first. Copy the executable, the generic Ports launcher, and replacement fonts:

    mkdir -p stage/Ports/custom-robo-starlet/bin
    install -m 755 build-arm64/custom-robo-starlet stage/Ports/custom-robo-starlet/bin/
    install -m 755 'ports/Custom Robo.sh' 'stage/Ports/Custom Robo.sh'
    python3 tools/fetch_fonts.py stage/Ports/custom-robo-starlet/sys

The font helper downloads the two openly licensed replacement IPL fonts and their notice from the pinned Dolphin source revision. It does not fetch a Nintendo IPL. You can also obtain them from your own Dolphin installation. See [NOTICES.md](NOTICES.md).

Copy the staged port onto the handheld's Ports folder. Place your own US ISO at Ports/custom-robo-starlet/game.iso. If you already have a Custom Robo Ports entry, do not overwrite it or change its data directory without first preserving that version. The generic direct-ISO launcher uses a separate cache-upstream-v2 directory and does not consume any old compiled cache. Where SD space is tight, the runtime can use an isolated RAM cache for that boot, while keeping settings on the card. First launch translates the executable locally and shaders may need warming.

The launcher opens the settings menu and seeds half-EFB 320x240, shadows on, frame skip and fast transforms on. Native 640x480 remains selectable. FPS and speed overlay toggles remain optional. Supported stock CPU and memory-frequency settings are applied only if the firmware exposes the exact advertised values; the prior settings are restored on exit or at the thermal threshold. Never disable system thermal protection or overclock the handheld to run this port.

The historical December 24 ZyperOS extracted-disc-tree upgrade launcher, which uses the existing local companion and original preparation command, is preserved under [ports/zyperos-existing-tree](ports/zyperos-existing-tree/README.md). Its exact version-specific paths and installation checks are for that earlier private installation, not the current standalone runtime, a public ROM/package download, or a generic installer. Use Quick start for a fresh installation.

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
    c++ -std=c++17 -pthread -I.deps/starlet/src/gx/gles tests/cache_scheduling.cpp -o build-test/test-cache
    build-test/test-cache
    python3 tools/audit_source.py

A controller-only synthetic test is available after preparing the pinned sources (SDL 2.24+ development headers and virtual-controller support required):

    c++ -std=c++20 -pthread -I.deps/starlet/include $(sdl2-config --cflags) \
        tests/rumble.cpp .deps/starlet/src/host/controllers.cpp \
        $(sdl2-config --libs) -ldl -o build-test/test-rumble
    build-test/test-rumble

Exit code 77 means virtual controllers are unavailable or physical controllers are attached; the synthetic test never drives physical controllers. Benchmark with FPS admission disabled to expose headroom and a second normal capped run to check real-world pacing; record actual match-clock speed and unique presented FPS separately. Keep game-derived captures/caches local.

After the ARM64 build, run the independent GX finish-ordering regression using the newly built static libraries (no disc required):

    cd build-arm64
    aarch64-linux-gnu-g++ -std=c++17 -O2 \
        -I../.deps/gc-recomp/runtime/include -I../.deps/starlet/include \
        ../tests/gx_pending_finish_run.cpp -o test-gx-pending-finish \
        gc-recomp/runtime/libgcrt.a starlet/src/gx/libstarlet_gx.a \
        starlet/src/card/libstarlet_card.a starlet/src/dsp/libstarlet_dsp.a \
        starlet/src/dsp/libstarlet_dsp_recording.a starlet/src/ios/libstarlet_ios.a \
        starlet/src/disc/libstarlet_disc.a starlet/src/disc/libstarlet_zstd.a -ldl -pthread

Run ./test-gx-pending-finish on ARM64 (use c++ instead of the cross compiler for a native ARM64 build). A cross-building workstation can run the binary through a configured ARM64 QEMU userspace. See [Gekko's upstream fix](https://github.com/Producdevity/gekko-recomp/commit/06584e451669f02ed22f8704247ac4fb86cf6487).

## Credits and license

- [Producdevity / Gekko Recomp](https://github.com/Producdevity/gekko-recomp), [Starlet](https://github.com/Producdevity/starlet), and their contributors for building the core recompiler/device/runtime and graphics/audio/input layer.
- [Producdevity / SBC handheld development skill](https://github.com/Producdevity/sbc-handheld-development-skill) for handheld profiling and packaging guidance.
- [ZyperOS](https://github.com/tarikbc/ZyperOS), [PortMaster](https://github.com/PortsMaster/PortMaster-New), SDL2, Mesa/Panfrost and Khronos OpenGL ES for the target operating environment.
- [Dolphin](https://github.com/dolphin-emu/dolphin) contributors and Google for the separately fetched replacement fonts; Zstandard contributors for compressed disc reading.
- NOISE and StudioFAKE developed the original GameCube game, published by Nintendo. This independent project is not affiliated with or endorsed by the original developers or Nintendo. The game, its assets, trademarks, and translated copies of its executable are not licensed by this project.
- Pixel II testers for hardware/control/audio/gameplay reports.

Port source and patches are licensed under GPL-3.0-only. See [LICENSE](LICENSE) and [NOTICES.md](NOTICES.md) for dependency and attribution details.
