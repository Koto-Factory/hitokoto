#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Makes the program's icons of Windows and macOS from icons/hitokoto.svg, with ImageMagick (magick,
# or convert of ImageMagick 6):
#   icons/hitokoto.ico   Windows, every size up to 256 pixels
#   icons/hitokoto.icns  macOS, a PNG per size from 16 to 1024 pixels
# ImageMagick cannot write ICNS (it wrote an SVG under that name, which macOS does not show), so
# the script packs the PNGs itself; the test S049_TheBundleIconIsAnIcnsFile checks the result.
# Run it after a change of the logo and commit both files.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
svg="$root/icons/hitokoto.svg"
ico="$root/icons/hitokoto.ico"
icns="$root/icons/hitokoto.icns"

if command -v magick >/dev/null; then im=(magick); else im=(convert); fi
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

"${im[@]}" -density 256x256 -background transparent "$svg" -define icon:auto-resize -colors 256 \
    "$ico"

# A big-endian unsigned 32-bit number, as ICNS writes its lengths.
be32() {
    printf "\\$(printf '%03o' $(($1 >> 24 & 255)))\\$(printf '%03o' $(($1 >> 16 & 255)))"
    printf "\\$(printf '%03o' $(($1 >> 8 & 255)))\\$(printf '%03o' $(($1 & 255)))"
}

# The types of ICNS with their sizes in pixels: icp4/icp5 16 and 32, ic07/ic08/ic09 128 to 512,
# and the Retina pairs ic11 to ic14 and ic10 at twice the size of their points.
entries="icp4:16 ic11:32 icp5:32 ic12:64 ic07:128 ic13:256 ic08:256 ic14:512 ic09:512 ic10:1024"
body="$tmp/body"
: >"$body"
for entry in $entries; do
    type="${entry%%:*}"
    px="${entry##*:}"
    png="$tmp/$type.png"
    # No time chunks, so the file changes only when the logo does.
    "${im[@]}" -background none -density 384 "$svg" -resize "${px}x${px}" -strip \
        -define png:exclude-chunks=date,time "PNG32:$png"
    length=$(($(wc -c <"$png") + 8))
    { printf '%s' "$type"; be32 "$length"; cat "$png"; } >>"$body"
done
{ printf 'icns'; be32 $(($(wc -c <"$body") + 8)); cat "$body"; } >"$icns"
