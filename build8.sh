#!/usr/bin/env bash
set -eo pipefail
root="$HOME/bearpi-os-course"
share=$(cd "$(dirname "$0")" && pwd -P)
dest="$share/BearPiOut"
mkdir -p "$dest"
cd "$root"
source "$root/env.sh"
set -u
tmp=$(mktemp -d "$root/eight-XXXXXXXX")
out="$dest/$(basename "$tmp")"
src="$root/bearpi-hm_nano"
sample="$src/applications/BearPi/BearPi-HM_Nano/sample"
mkdir "$out"
cd "$tmp"
cp -R "$share/studio8_oled" .
cp "$sample/BUILD.gn" "$tmp/before.gn"
if [[ -d "$sample/studio8_oled" ]]; then cp -a "$sample/studio8_oled" "$tmp/before-studio"; fi
cp -R studio8_oled "$sample/"
# Restore the existing sample selection even if the compiler stops.
trap 'cp "$tmp/before.gn" "$sample/BUILD.gn"' EXIT
sed -E -i 's/^[[:space:]]*"(lvgl_oled:lvgl_display|studio(6(pig)?|7|8)_oled:studio_display)"/        "studio8_oled:studio_display"/' "$sample/BUILD.gn"
grep -E '^[[:space:]]*"studio8_oled:studio_display"' "$sample/BUILD.gn"
cd "$src"
if ! python build.py BearPi-HM_Nano 2>&1 | tee "$tmp/build.log"; then
    cp "$tmp/build.log" "$out/build.log"
    grep -m 10 -Ei 'FAILED:|error:|undefined reference|overflowed' "$tmp/build.log" | cut -c1-260 || true
    echo "STUDIO81 BUILD FAILED: $out/build.log"
    exit 1
fi
cp "$tmp/build.log" "$out/build.log"
file=Hi3861_wifiiot_app_allinone.bin
bin="out/BearPi-HM_Nano/$file"
for mark in 'BearPi STUDIO81 LVGL 8.3.11 start' 'key_f1' 'STUDIO81 keypad ready' 'STUDIO81 END' 'STUDIO81 SNAP' 'STUDIO81 SUITE' 'STUDIO81 MEM' 'STUDIO81 LVGL first frame' 'STUDIO81 BENCH' 'STUDIO81 LAB'; do
    LC_ALL=C grep -aFq "$mark" "$bin" || { echo "Missing marker $mark";exit 2; }
done
if LC_ALL=C grep -aEq 'BearPi (ENV )?LVGL 8[.]3[.]11 OLED start|BearPi ENV LVGL|BearPi DEMO3 LVGL|BearPi STUDIO[567](PIG)? LVGL' "$bin"; then
    echo 'Old display task still linked';exit 3
fi
cp "$bin" "$out/"
cmp "$bin" "$out/$file"
sha256sum "$bin" | tee "$out/check.txt"
echo "STUDIO81 EXPORT OK: $out/$file"
