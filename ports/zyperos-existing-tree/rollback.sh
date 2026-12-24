#!/bin/sh
set -eu
root=/roms/Ports/custom-robo-pixel2/starlet
backup="$root/run-rollback-eab198398e7d.sh"
old="$root/graphics-menu-eab198398e7d/custom-robo-starlet"
test -x "$backup"
test -x "$old"
grep -q 'graphics-menu-eab198398e7d' "$backup"
printf '%s  %s\n' 'eab198398e7d679c1e3849c6752214149fcfa340035ee32cad39784e0bedf985' "$old" | sha256sum -c -
if ps w | grep -E '[c]ustom-robo-starlet.*(disc-source.iso|--setup)' >/dev/null; then
    echo 'Exit Custom Robo before rollback' >&2; exit 1
fi
temp="$root/.run-rollback.$$"
cp -p "$backup" "$temp"
sh -n "$temp"
mv -f "$temp" "$root/run.sh"
sync
cmp -s "$root/run.sh" "$backup"
echo 'Original launcher restored; no saves or caches deleted.'
