# GKD Pixel 2 performance checkpoint — 2026-12-24

## Real four-robot route

Four isolated hardware runs used the same scripted Versus 2-on-2 arena route, a scratch early save, the native AX high-level audio path, and four independently observed HP counters. The battle timer started at 10800 fields, and the active timed observation covered approximately 30.42 wall-clock seconds. The hardware renderer was Mali-G31 Panfrost, OpenGL ES 3.1. For automated runs the display backend was offscreen at 1024x768; internal EFB size was selected independently. This is a hardware-rendered benchmark, not a claim of identical visible LCD timing. The route and scene were matched, but RNG and input timing were non-identical, so the runs were not matched by exact battle tick/state sequence.

| Configuration | Whole-observation game clock | Mean unique presented FPS* | Mean newly drawn FPS* | Complete qualifying windows (>=98% and >=28 FPS) |
| --- | ---: | ---: | ---: | ---: |
| Prior installed runtime, warm native 640x480 | 48.27% | 10.04 | not recorded | 0/5 |
| Updated upstream, cold native 640x480 | 69.16% | 21.12 | 21.16 | 0/5 |
| Updated upstream, warm native 640x480 | 63.84% | 19.24 | 19.20 | 0/5 |
| Updated upstream, half-EFB 320x240 + supported stock CPU/DMC profile | **97.01%** | **29.30** | **29.30** | **2/4** |

*Mean of complete active combat windows, approximately five seconds each, excluding setup, loading, and final partial windows. The whole-observation speed is the decrease of the original match-clock timer divided by elapsed wall time and 59.94 fields/s; display FPS counts new framebuffer copy serials, not duplicate swaps.

The four complete half-EFB windows measured 94.67% / 28.8 FPS, 98.67% / 29.6 FPS, 99.33% / 29.6 FPS, and 97.00% / 29.2 FPS. Last observed live speed sample was 100%; the actual route average remains slightly below the 98% target. Four robot HP bars and effects were visually checked; half-EFB makes the scene and HUD visibly softer.

The original runtime benchmark above is native, not the prior adaptive/half-resolution setting. The best older half/adaptive experimental route had previously measured about 82.50% clock and 16.64 presented FPS under its own test conditions and is not an exact A/B. Native same-settings results are the appropriate comparison. No claim is made that frame timing is identical across every arena or story sequence.

## Profile and installation validation

The half-profile uses the firmware-advertised stock CPU 1512 MHz and stock DMC 1056 MHz maximum, not an overclock, with a 65 C thermal release watchdog. Original CPU governor and DMC maximum are restored on exit. No GPU clock, voltage, kernel, or firmware changes are required. All four route processes exited normally; original executable and save-file checksum checks passed. One pictured active half-EFB moment showed 29.5 FPS and 98% speed.

The trial was installed into the existing single Ports entry. Its offscreen launcher/menu wait and controlled exit were tested, as were the existing disc companion and font setup; physical controller input in the menu was not exercised in the offscreen benchmark. The source build preserves the established button mapping and exit chord. Original launcher, executable, old caches and saves were retained, and the new translator cache is named GXCE01.pixel-uploads-v2.gcbe. No ROM, generated guest code, media, saves or binary releases are included here.

## Scope of this source export

The project compiles a host ARM64 runtime from the pinned public source repositories. The game is translated locally from the player's own disc. The exact tested runtime source and combined patches are published here, along with launcher sources; optional settings and diagnostics are not promises of universal 98%/28 FPS performance.

The published source was independently reconstructed from fresh checkouts of the exact pinned dependency commits. All eleven locally patched upstream source files matched the tested checkout after normalizing line endings. The reconstructed source built and linked successfully as ARM64 (GCC 13) and both native game-free unit tests passed. No game data was required to build or test the host runtime.

## December 25 Gekko comparison

Four hardware offscreen runs used the same Versus 2-on-2 route and half-EFB 320×240 profile, identical supported stock CPU/DMC settings, and warmed scratch shader caches. The installed runtime was kept separate; all tests exited normally and installed and personal save checksums remained unchanged. RNG and character states differed, so results are approximate route comparisons rather than tick-exact replays.

| Runtime | Whole active observation game clock | Mean of six presented-FPS windows | Lowest sampled FPS |
| --- | ---: | ---: | ---: |
| Installed runtime (30.427 seconds) | 97.83% | 29.03 | 27.2 |
| Upstream full candidate as received (30.417 seconds; rejected lifetime regression) | 96.93% | 27.97 | 22.0 |
| Full candidate with corrected draw-done regression (30.423 seconds) | 95.27% | 27.60 | 23.2 |
| FIFO-only candidate (30.419 seconds) | 97.53% | 28.97 | 27.2 |

Timing uses completed battle updates over elapsed wall time at the original 60 Hz rate, not the display FPS. Presented FPS windows are approximate five-second samples of new frames while the four robots were active. Temporary shader-loading stalls and differing combat behavior contribute to variation. The newer candidate did not deliver a reproducible performance improvement and was not installed. Source dependencies remain pinned to the retained build.


## December 28 — verified timer-free motor handling

The retained standalone port was updated with the guest SI motor command path and
serialized SDL controller lifetime/motor access, including a nonblocking legacy quit
callback. This is a correctness/input change, not a claim of added rendering speed.

A recorded real 30.416-second four-robot Versus run on GKD Pixel II using the
established half-EFB and stock performance profile measured **97.744% match-clock
speed**, **29.333 mean unique presented FPS** over six complete windows (lowest
28.6). The motor trace recorded nine genuine game-driven start/stop pairs; the
implementation does not synthesize vibration events or periodically renew the motor.
Ordinary in-game saves were isolated during QA.

The published runtime uses the same pinned bases and a combined source patch for
each dependency. Optional experimental graphics changes which did not produce a
repeatable improvement are intentionally absent.

Fresh dependency checkouts at the published revisions applied the combined patches twice without changes; all 15 patched source files matched the previously tested standalone sources after line-ending normalization. The clean ARM64 host build linked successfully, host pacing/retrace tests passed, and the ARM64 SDL virtual-controller regression passed. A private offscreen QEMU run generated its own translation from the user-provided disc, booted, and stopped normally. The fresh linked binary is not byte-identical to the earlier object-level hardware candidate; the native measurements above describe that source-equivalent prior build, rather than a new hardware measurement of this rebuilt ELF.


## December 29 — graphics finish-ordering correctness

Backported the upstream GX draw-done sequencing mechanism and the accepted
[Gekko v0.5.1 pending-gather fix](https://github.com/Producdevity/gekko-recomp/commit/06584e451669f02ed22f8704247ac4fb86cf6487)
onto this port's older pinned runtime. The stock runtime failed the synthetic
pending-gather and display-list lifetime regressions. The correction passed both
plus FIFO and synchronization regressions in separate ARM64 QA.

In the standalone source build, the bundled synthetic regression reported no
early finish or pending gather and read the expected later list token (17). Fresh
dependency setup succeeded twice, the ARM64 standalone runtime rebuilt from
source, and a private offscreen ARM64 run translated the original local disc
into 3,604 functions, booted, and exited normally. A separate native candidate
passed four-player Customize, menu navigation and audio checks at the normal
30 FPS limit. Actual four-player combat with the exact latest timing correction
has not been completed; the December 28 battle benchmark is still the earlier
standalone motor build, not a fresh measurement of this correction.

No FPS improvement is claimed from the timing fix. Do not infer frame rate from
the original game-clock speed or QEMU boot smoke.


## December 30 — cache scheduling and experimental checkpoint variant

A four-robot native Pixel II comparison at the 30 FPS cap measured match-clock speed 95.96% versus 96.70% and 28.84 versus 28.96 newly drawn FPS. Measured buffer-name wait fell from 1.062 s to 0.681 s; long presentation gaps fell from 16/1442 to 10/1448. The separate uncapped measurements had different evolving AI workloads and are not an exact matched throughput comparison. No claim of full-speed operation in every fight is made.

The hardware-tested checkpoint-capable predecessor completed a real battle quit-save in 17.864 s (~54.4 MB) and resumed the battle, sound and controls from cold. Normal memory-card save files remained unchanged. The public source now provides the separate optional checkpoint hooks; that exact fresh public raw-ISO package has not been validated on the handheld. It requires compatible save-state firmware. Both new source variants cross-compiled successfully with ARM64 GCC; synthetic pacing, retrace, shader pool and bounded wait tests passed.
