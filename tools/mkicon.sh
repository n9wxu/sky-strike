#!/bin/sh
# icon.png (1024x1024) -> .icns:  mkicon.sh icon.png out.icns
set -e
src=$1; out=$2
set_dir=$(mktemp -d)/skystrike.iconset
mkdir -p "$set_dir"
for s in 16 32 128 256 512; do
    sips -s format png -z $s $s "$src" --out "$set_dir/icon_${s}x${s}.png" >/dev/null
    d=$((s * 2))
    sips -s format png -z $d $d "$src" --out "$set_dir/icon_${s}x${s}@2x.png" >/dev/null
done
iconutil -c icns "$set_dir" -o "$out"
rm -rf "$(dirname "$set_dir")"
