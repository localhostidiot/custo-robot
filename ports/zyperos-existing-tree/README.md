# Existing ZyperOS local extracted-disc companion installation

This directory preserves the actual launcher source, install checks, and rollback source used for the December 24 GKD Pixel 2 trial. It is not a generic installer or a packaged commercial game. It assumes the known previous private installed Custom Robo launcher/runtime, with an existing local extracted disc companion, fonts and a single existing Ports entry. No disc companion, game code, assets, generated caches, user saves or runtime binaries are distributed here.

The source build target is custom-robo-starlet. The existing-tree installer checks the exact old and new runtime hashes from the validated device before activating; a different toolchain can produce a different host executable hash and will be refused. Developers with a fresh setup should use the generic direct-ISO instructions and launcher instead.

The trial retained the original version-specific binary, backed up the previous launcher, and left its old cache and original saves untouched. It seeded 320x240 half-EFB with shadows on, frame skip and fast transforms enabled, preserving the user's existing FPS and speed overlay preferences. It uses a separate v2 cache and preserves settings on the card if the translation/shader cache must be temporary due to limited storage.

The exact tested host launcher enables only device-advertised CPU 1512 MHz and DMC 1056 MHz maximum where original settings match the guarded conditions. It restores the original governor and frequency ceiling on exit or at 65 C. No overclock, GPU or voltage change is requested.

For the previously verified installation only, an authorized local upgrade stages custom-robo-starlet (locally built and matching the validated SHA), run-upstream-v2.sh, install.sh and rollback.sh, then executes install.sh while the handheld is idle. It does not create an additional Ports entry. rollback.sh restores the prior saved run.sh without removing any saves or caches. The exact known install target paths are intentionally fixed to avoid affecting a different port layout. No staged binary is published.

See [performance evidence](../../PERFORMANCE.md) for the actual benchmark and caveats. This trial was activated on the tested handheld; the offscreen launcher/menu waited successfully and controlled exit restored the clocks, but physical menu controls remain to be checked interactively.
