#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
backup="$root/run-rollback-eab198398e7d.sh"
runtime="$root/upstream-v2-0c2ad190a74f/custom-robo-starlet"
test -x "$backup"
# Keep the original disc-companion preparation path and Ports shelf integration.
if [ "${1:-}" = --prepare ]; then exec "$backup" --prepare; fi
test "$#" -eq 0
test -x "$runtime"
overlay=$("$backup" --prepare)
test -r "$overlay/ascii_test.tpl"
test -r "$root/disc-source.iso"
test -r "$root/sys/font_western.bin"
test -r "$root/sys/font_japanese.bin"
persistent="$root/cache-upstream-v2"
mkdir -p "$root/saves" "$persistent"
# The v2 translation cache and shader cache never overwrite the previous release.
# If the SD card is tight, use RAM-backed cache for this boot, but retain settings.
cache="$persistent"
temporary=0
free_kb=$(df -k "$root" | awk 'END {print $4}')
case "$free_kb" in ''|*[!0-9]*) echo 'Cannot check SD free space'; exit 1;; esac
if [ -f "$persistent/GXCE01.pixel-uploads-v2.gcbe" ] && [ "$free_kb" -ge 12288 ]; then
    : # Existing warm v2 cache can be reused if at least 12 MiB remains.
elif [ "$free_kb" -lt 40960 ]; then
    tmp_free=$(df -k /tmp | awk 'END {print $4}')
    case "$tmp_free" in ''|*[!0-9]*) echo 'Cannot check RAM cache free space'; exit 1;; esac
    test "$tmp_free" -ge 65536 || { echo 'Custom Robo: free space before launch'; exit 1; }
    cache=/tmp/custom-robo-upstream-v2-cache-0c2ad190a74f
    test ! -L "$cache"
    mkdir -p "$cache"
    temporary=1
fi
settings="$persistent/startup-settings.conf"
if [ ! -f "$settings" ]; then
    printf '2 1 1 1 0 0\n' > "$settings"
fi
if [ "$temporary" = 1 ]; then cp "$settings" "$cache/startup-settings.conf"; fi
export SDL_AUDIODRIVER=${SDL_AUDIODRIVER:-alsa} SDL_JOYSTICK_HIDAPI=0
export PILOT_IPL_FONT_DIR="$root/sys"
export MESA_SHADER_CACHE_DIR="$cache" XDG_CACHE_HOME="$cache"
unset GCRT_DSP_LLE GCRT_VIRTUAL_TIME GCRT_DSP_COMPARE GCRT_INPUT_OVERRIDE GCRT_FRAME_TRACE STARLET_AUDIO_PROBE GCRT_SHADING_EXACT GCRT_LOGIC_TRACE GCRT_VI
export GC_TREE_SENTINEL="$root/disc-source.iso" GC_TREE_FILES="$overlay" GC_TREE_BASE="$root/missing-disc-data.tree.rvz"
export GCRT_VI_CREDIT=1 GCRT_MATRIX_FAST=1 GCRT_MATRIX_UPLOAD=1 GCRT_FRAME_SKIP=2
export GCRT_STATION_FRAME_SKIP=1 GCRT_BATTLE_FRAME_SKIP=1 GCRT_DSP_AX_WORKER=1
ulimit -c 0
log="$root/last-run-upstream-v2.log"
printf 'Custom Robo upstream v2: cache=%s temporary=%s\n' "$cache" "$temporary" > "$log"
M=/sys/class/devfreq/dmc
raised=0
C=/sys/devices/system/cpu/cpufreq/policy0
cpu_raised=0
old_governor=$(cat "$C/scaling_governor" 2>/dev/null || true)
restore_performance() {
    if [ "$cpu_raised" = 1 ] && [ "$(cat "$C/scaling_governor" 2>/dev/null || true)" = performance ]; then
        printf '%s\n' "$old_governor" > "$C/scaling_governor" || true
    fi
    if [ "$raised" = 1 ] && [ "$(cat "$M/max_freq" 2>/dev/null || true)" = 1056000000 ]; then
        printf '328000000\n' > "$M/max_freq" || true
    fi
}
trap 'restore_performance' EXIT
game=0
watch=0
signal_exit() {
    if [ "$game" -gt 0 ]; then kill -TERM "$game" 2>/dev/null || true; fi
    restore_performance
    exit 130
}
trap signal_exit HUP INT TERM
if [ "${CR_MEMORY_PROFILE:-performance}" != original ] &&
   test -w "$M/max_freq" &&
   [ "$(cat "$M/max_freq" 2>/dev/null || true):$(cat "$M/min_freq" 2>/dev/null || true):$(cat "$M/governor" 2>/dev/null || true)" = 328000000:328000000:performance ] &&
   grep -qw 1056000000 "$M/available_frequencies"; then
    raised=1
    if ! printf '1056000000\n' > "$M/max_freq"; then raised=0; fi
    if [ "$raised" = 1 ] && [ "$(cat "$M/cur_freq" 2>/dev/null || true)" != 1056000000 ]; then
        restore_performance; raised=0
    fi
fi
if [ "${CR_CPU_PROFILE:-performance}" != original ] &&
   [ "$old_governor" = ondemand ] &&
   test -w "$C/scaling_governor" &&
   [ "$(cat "$C/scaling_max_freq" 2>/dev/null || true)" = 1512000 ] &&
   grep -qw 1512000 "$C/scaling_available_frequencies" &&
   grep -qw performance "$C/scaling_available_governors" &&
   [ "$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || printf 65000)" -lt 60000 ]; then
    cpu_raised=1
    if ! printf 'performance\n' > "$C/scaling_governor"; then cpu_raised=0; fi
    if [ "$cpu_raised" = 1 ] && [ "$(cat "$C/scaling_governor" 2>/dev/null || true)" != performance ]; then
        restore_performance; cpu_raised=0
    fi
fi

cd "$root"
printf 'Stock performance: cpu=%s dmc=%s temp=%s\n' "$(cat "$C/scaling_cur_freq" 2>/dev/null || true)" "$(cat "$M/cur_freq" 2>/dev/null || true)" "$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || true)" >> "$log"
LD_PRELOAD="$root/tree-arm64.so" "$runtime" "$GC_TREE_SENTINEL" "$root/saves" "$cache" --setup >> "$log" 2>&1 &
game=$!
if [ "$raised" = 1 ] || [ "$cpu_raised" = 1 ]; then
    # This watcher also restores frequency if the parent is killed and the game exits.
    # If the device becomes hot, reduce frequency but don't terminate a player mid-save.
    (
        while kill -0 "$game" 2>/dev/null; do
            temp=$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || printf 0)
            if [ "$temp" -ge 65000 ]; then
                printf 'CPU and memory performance modes released due to temperature.\n' >> "$log"
                restore_performance
                break
            fi
            sleep 5
        done
        restore_performance
    ) &
    watch=$!
fi
rc=0; wait "$game" || rc=$?
restore_performance
if [ "$temporary" = 1 ] && [ -f "$cache/startup-settings.conf" ]; then
    tmp="$settings.tmp.$$"
    cp "$cache/startup-settings.conf" "$tmp" && mv -f "$tmp" "$settings" || true
fi
if [ "$watch" -gt 0 ]; then kill "$watch" 2>/dev/null || true; fi
trap - EXIT
exit "$rc"
