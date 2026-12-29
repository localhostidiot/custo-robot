# Source and dependency notices

The port’s host sources and patches are GPL-3.0-only. The combined patches in `patches/` modify the following GPLv3 projects to add the port’s controls, IPL font loading, graphics and audio fixes, and station-specific frame pacing.

| Source | Pinned revision | License |
| --- | --- | --- |
| Gekko Recomp (formerly gc-recomp), Producdevity | [`bfaa0a5`](https://github.com/Producdevity/gekko-recomp/commit/bfaa0a5f0ccdb1a47e81d4fc0efe3118f9ef0df8) | [GPLv3](https://github.com/Producdevity/gekko-recomp/blob/bfaa0a5f0ccdb1a47e81d4fc0efe3118f9ef0df8/LICENSE) |
| Starlet, Producdevity | [`07e4e28`](https://github.com/Producdevity/starlet/commit/07e4e28f070c8594f8e8daa8a10a383ba9a8b889) | [GPLv3](https://github.com/Producdevity/starlet/blob/07e4e28f070c8594f8e8daa8a10a383ba9a8b889/LICENSE) |
| Zstandard decoder, Meta Platforms and affiliates | [`794ea1b`](https://github.com/facebook/zstd/commit/794ea1b0afca0f020f4e57b6732332231fb23c70) | [BSD-3-Clause](licenses/zstd.txt) for this build |

The launcher uses the system’s SDL2 and OpenGL ES libraries. The build uses Starlet’s high-level AX audio model. The optional Dolphin low-level DSP interpreter is disabled in this configuration.

The optional font download uses the Droid Sans–based replacement fonts from Dolphin revision [`44f6a70`](https://github.com/dolphin-emu/dolphin/commit/44f6a703cbf2c49cbb31264126afc28a0debd827), copyright 2006–2014 Google Corporation. The [font notice and Apache 2.0 license](licenses/Dolphin-fonts.txt) are included as text. The font binaries are downloaded separately.

Custo Robot is an unofficial project. Custom Robo identifies the original game and disc this port supports. The game, its assets, and translated copies of its executable retain their own rights and are outside this project’s license. The build compiles the Starlet host program, and first launch creates a separate translation cache from the user’s own disc. Publication for this project is source-only.

The December 24 source update uses the upstream Gekko Recomp and Starlet revisions above, with the port-specific changes in the two combined upstream-20261224 patches. Earlier patches are available in Git history but must not be applied alongside these. The source preparation script pins only these two combined patches.


The GX pending-finish regression in tests/gx_pending_finish_run.cpp is the
synthetic test from [Gekko Recomp commit 06584e4](https://github.com/Producdevity/gekko-recomp/commit/06584e451669f02ed22f8704247ac4fb86cf6487),
licensed GPL-3.0-only with the upstream project. The older-runtime sequencing
backport is provided in the port's Gekko patch. This test contains no game data.
