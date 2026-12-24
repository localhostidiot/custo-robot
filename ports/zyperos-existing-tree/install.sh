#!/bin/sh
# Usage: sh /tmp/custom-robo-upstream-install/install.sh
# Requires stopped game; only this known original release is upgraded.
set -eu
stage=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
root=/roms/Ports/custom-robo-pixel2/starlet
newsha=0c2ad190a74f6035fd164f0350771045b7396ccbeef2418423f4315fd847ab30
oldsha=eab198398e7d679c1e3849c6752214149fcfa340035ee32cad39784e0bedf985
old="$root/graphics-menu-eab198398e7d/custom-robo-starlet"
newdir="$root/upstream-v2-0c2ad190a74f"
backup="$root/run-rollback-eab198398e7d.sh"
persistent="$root/cache-upstream-v2"
test "$(uname -m)" = aarch64
test -d "$root" && test -x "$root/run.sh"
test -x "$old"
test -r "$stage/custom-robo-starlet"
test -r "$stage/run-upstream-v2.sh"
test ! -e "$backup" && test ! -e "$newdir"
grep -q 'graphics-menu-eab198398e7d' "$root/run.sh"
grep -q -- '--prepare' "$root/run.sh"
if ps w | grep -E '[c]ustom-robo-starlet.*(disc-source.iso|--setup)' >/dev/null; then
    echo 'Custom Robo is active. Exit it before installing.' >&2; exit 1
fi
printf '%s  %s\n' "$oldsha" "$old" | sha256sum -c -
printf '%s  %s\n' "$newsha" "$stage/custom-robo-starlet" | sha256sum -c -
sh -n "$stage/run-upstream-v2.sh"
free=$(df -k "$root" | awk 'END {print $4}')
case "$free" in ''|*[!0-9]*) exit 1;; esac
# 5.8 MB runtime, immediate config/log, and at least ~10MB remaining SD reserve.
test "$free" -ge 18000 || { echo 'Not enough space on SD for this runtime'; exit 1; }
saves_before="$stage/saves-before.sha"
(cd "$root"; find saves -type f -exec sha256sum {} \; | sort) > "$saves_before"
test -s "$saves_before"
# Stage and verify binary before changing launcher. Old runtime, cache, and user saves stay in place.
mkdir "$newdir"
cp "$stage/custom-robo-starlet" "$newdir/custom-robo-starlet.tmp"
printf '%s  %s\n' "$newsha" "$newdir/custom-robo-starlet.tmp" | sha256sum -c -
chmod 755 "$newdir/custom-robo-starlet.tmp"
mv "$newdir/custom-robo-starlet.tmp" "$newdir/custom-robo-starlet"
mkdir -p "$persistent"
test ! -f "$persistent/startup-settings.conf"
# Preserve FPS/speed HUD preferences (only if valid); seed tested half+shadows+skip+transforms.
fps=0
speed=0
if [ -r "$root/cache/startup-settings.conf" ]; then
    read -r width shadows skip transforms fps speed rest < "$root/cache/startup-settings.conf" || true
fi
case "$fps" in 0|1) ;; *) fps=0 ;; esac
case "$speed" in 0|1) ;; *) speed=0 ;; esac
printf '2 1 1 1 %s %s\n' "$fps" "$speed" > "$persistent/startup-settings.conf"
cp -p "$root/run.sh" "$backup"
chmod 755 "$backup"
cmp -s "$root/run.sh" "$backup"
temp="$root/.run-upstream-v2.$$"
cp "$stage/run-upstream-v2.sh" "$temp"
chmod 755 "$temp"
sh -n "$temp"
(cd "$root"; sha256sum -c "$saves_before")
# Existing top-level Ports entry remains unchanged; atomic swap affects only starlet/run.sh.
mv -f "$temp" "$root/run.sh"
sync
cmp -s "$stage/run-upstream-v2.sh" "$root/run.sh"
printf '%s  %s\n' "$newsha" "$newdir/custom-robo-starlet" | sha256sum -c -
printf '%s  %s\n' "$oldsha" "$old" | sha256sum -c -
(cd "$root"; sha256sum -c "$saves_before")
printf '%s\n' 'Activated Custom Robo upstream v2, with original run.sh rollback and separate v2 cache.'
df -k "$root" | tail -1
