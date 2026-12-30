#!/bin/sh
# Optional build only. The firmware, not this launcher, owns checkpoint state.
set -eu
ports=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
root="$ports/custom-robo-starlet"
runtime="$root/bin/custom-robo-starlet"
disc="${CUSTOM_ROBO_ISO:-$root/game.iso}"
fonts="${PILOT_IPL_FONT_DIR:-$root/sys}"
cache="$root/cache-upstream-v2"
test -x "$runtime" && test -r "$disc" && test -r "$fonts/font_western.bin" && test -r "$fonts/font_japanese.bin" || { echo 'Missing locally built runtime, disc or replacement fonts. See README.' >&2; exit 1; }
mkdir -p "$root/saves" "$cache"
if [ ! -f "$cache/startup-settings.conf" ]; then printf '2 1 1 1 0 0\n' > "$cache/startup-settings.conf"; fi
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-alsa}" SDL_JOYSTICK_HIDAPI=0 PILOT_IPL_FONT_DIR="$fonts"
export MESA_SHADER_CACHE_DIR="$cache" XDG_CACHE_HOME="$cache"
unset GCRT_DSP_LLE GCRT_VIRTUAL_TIME GCRT_DSP_COMPARE GCRT_INPUT_OVERRIDE GCRT_FRAME_TRACE STARLET_AUDIO_PROBE GCRT_SHADING_EXACT GCRT_LOGIC_TRACE GCRT_VI
export GCRT_VI_CREDIT=1 GCRT_MATRIX_FAST=1 GCRT_MATRIX_UPLOAD=1 GCRT_FRAME_SKIP=2 GCRT_STATION_FRAME_SKIP=1 GCRT_BATTLE_FRAME_SKIP=1 GCRT_DSP_AX_WORKER=1
export GCRT_STATE_PLAN_IDENTITY=1 GCRT_NAME_WAIT_EXISTING=1 GCRT_NAME_PRE_PRESENT=1
if [ -n "${ZY_STATE_FDS:-}" ]; then
    export LD_LIBRARY_PATH="/usr/lib/zyperos/states:${LD_LIBRARY_PATH:-/usr/lib64:/lib64}"
    export GCRT_STATE_GX_WORKER=1 GCRT_STATE_GL_WORKER=1 GCRT_STATE_ASYNC_PRESENT=1 GCRT_STATE_BOUNDED_FINISH=1 GCRT_STATE_FINISH_BOUNDARIES=4 GCRT_STATE_HEAP_TRIM=1
fi
ulimit -c 0
cd "$root"
exec "$runtime" "$disc" "$root/saves" "$cache" --setup --draw-rate 30 > "$root/last-run-zyperos.log" 2>&1
