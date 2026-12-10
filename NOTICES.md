# Source and dependency notices

The port’s host sources and patches are GPL-3.0-only. The patches in `patches/` modify the following GPLv3 projects to add the port’s controls, IPL font loading, graphics and audio fixes, and station-specific frame pacing.

| Source | Pinned revision | License |
| --- | --- | --- |
| gc-recomp, Producdevity | [`f047855`](https://github.com/Producdevity/gc-recomp/commit/f0478559373feaa08deac2a4a5f117d978b6cf21) | [GPLv3](https://github.com/Producdevity/gc-recomp/blob/f0478559373feaa08deac2a4a5f117d978b6cf21/LICENSE) |
| Starlet, Producdevity | [`6061a29`](https://github.com/Producdevity/starlet/commit/6061a292ed447f3600f484cc077e8d9f5d88e0ee) | [GPLv3](https://github.com/Producdevity/starlet/blob/6061a292ed447f3600f484cc077e8d9f5d88e0ee/LICENSE) |
| Zstandard decoder, Meta Platforms and affiliates | [`794ea1b`](https://github.com/facebook/zstd/commit/794ea1b0afca0f020f4e57b6732332231fb23c70) | [BSD-3-Clause](licenses/zstd.txt) for this build |

The launcher uses the system’s SDL2 and OpenGL ES libraries. The build uses Starlet’s high-level AX audio model. The optional Dolphin low-level DSP interpreter is disabled in this configuration.

The optional font download uses the Droid Sans–based replacement fonts from Dolphin revision [`44f6a70`](https://github.com/dolphin-emu/dolphin/commit/44f6a703cbf2c49cbb31264126afc28a0debd827), copyright 2006–2014 Google Corporation. The [font notice and Apache 2.0 license](licenses/Dolphin-fonts.txt) are included as text. The font binaries are downloaded separately.

Custo Robot is an unofficial project. Custom Robo identifies the original game and disc this port supports. The game, its assets, and translated copies of its executable retain their own rights and are outside this project’s license. The build compiles the Starlet host program, and first launch creates a separate translation cache from the user’s own disc. Publication for this project is source-only.
