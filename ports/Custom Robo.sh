#!/bin/sh
set -eu

ports=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
root="$ports/custom-robo-starlet"
runtime="$root/bin/custom-robo-starlet"
disc=${CUSTOM_ROBO_ISO:-"$root/game.iso"}
fonts=${PILOT_IPL_FONT_DIR:-"$root/sys"}

if [ ! -x "$runtime" ]; then
    printf 'Install the AArch64 build at %s\n' "$runtime" >&2
    exit 1
fi
if [ ! -f "$disc" ] || [ ! -r "$disc" ]; then
    printf 'Place your own US Custom Robo ISO at %s\n' "$disc" >&2
    exit 1
fi
if [ ! -r "$fonts/font_western.bin" ] || [ ! -r "$fonts/font_japanese.bin" ]; then
    printf 'Install the replacement IPL fonts in %s\n' "$fonts" >&2
    exit 1
fi

mkdir -p "$root/saves" "$root/cache"
export PILOT_IPL_FONT_DIR="$fonts"
export SDL_AUDIODRIVER=${SDL_AUDIODRIVER:-alsa} SDL_JOYSTICK_HIDAPI=0
export MESA_SHADER_CACHE_DIR=${MESA_SHADER_CACHE_DIR:-"$root/cache"}
export XDG_CACHE_HOME=${XDG_CACHE_HOME:-"$root/cache"}
export GCRT_VI_CREDIT=${GCRT_VI_CREDIT:-1} GCRT_MATRIX_FAST=${GCRT_MATRIX_FAST:-1}
export GCRT_MATRIX_UPLOAD=${GCRT_MATRIX_UPLOAD:-1}
export GCRT_FRAME_SKIP=${GCRT_FRAME_SKIP:-2} GCRT_STATION_FRAME_SKIP=${GCRT_STATION_FRAME_SKIP:-1}
export GCRT_BATTLE_FRAME_SKIP=${GCRT_BATTLE_FRAME_SKIP:-1}

exec "$runtime" "$disc" "$root/saves" "$root/cache" > "$root/last-run.log" 2>&1
