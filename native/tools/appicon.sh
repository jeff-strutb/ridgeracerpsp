#!/bin/sh
# Makes every system's icon from the one picture, native/icon/icon.jpg (square). What it makes is kept beside the
# picture, so that a build needs none of these tools: run this again only when the picture changes, on a Mac.
#
#   native/tools/appicon.sh
#
#   ios.png       1024, whole: the system rounds it
#   macos.icns    16 to 1024, rounded with the margin that a Mac's icons have
#   windows.ico   16 to 256, in the program
#   linux.png     256, beside the program
#   android.png   432, an adaptive icon's 108 units: the picture in the 72 that show, its edges mirrored around it
#
# Needs ffmpeg ($FFMPEG, or on the path), Python 3 and iconutil.
set -e
cd "$(dirname "$0")/../icon"
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
ff() { "${FFMPEG:-ffmpeg}" -nostdin -v error -y "$@"; }
to() { echo "scale=$1:$1:flags=lanczos+accurate_rnd+full_chroma_int"; }

ff -i icon.jpg -vf "$(to 1024),format=rgb24" -frames:v 1 ios.png
ff -i icon.jpg -vf "$(to 256),format=rgb24" -frames:v 1 linux.png
ff -i icon.jpg -vf "$(to 288),format=gbrp,pad=432:432:72:72,fillborders=72:72:72:72:mirror,format=rgb24" \
    -frames:v 1 android.png

# the Mac's shape: 824 of 1024, straight sides and corners that begin 237 before the end, as Apple's radius of 185
# with its soft start does; drawn at twice the size for a smooth edge
ff -i icon.jpg -vf "$(to 1648),format=gbrap,pad=2048:2048:200:200:black@0,geq=r='r(X,Y)':g='g(X,Y)':b='b(X,Y)':\
a='255*lte(pow(max(abs(X-1023.5)-350,0)/474,2.67)+pow(max(abs(Y-1023.5)-350,0)/474,2.67),1)',format=rgba" -frames:v 1 "$w/mac.png"
set="$w/macos.iconset"
mkdir "$set"
for n in 16 32 128 256 512; do
    ff -i "$w/mac.png" -vf "$(to $n)" -frames:v 1 "$set/icon_${n}x$n.png"
    ff -i "$w/mac.png" -vf "$(to $((n * 2)))" -frames:v 1 "$set/icon_${n}x$n@2x.png"
done
iconutil -c icns -o macos.icns "$set"

# Windows: plain bitmaps, and PNG for the largest (ffmpeg's own .ico cuts the bitmaps' masks short)
sizes="16 20 24 32 40 48 64 96"
for s in $sizes; do
    ff -i icon.jpg -vf "$(to "$s"),format=bgra,vflip" -frames:v 1 -f rawvideo "$w/$s.bgra"
done
ff -i icon.jpg -vf "$(to 256),format=rgba" -frames:v 1 "$w/256.png"
# shellcheck disable=SC2086
python3 - "$w" $sizes <<'PY'
import struct, sys
w, sizes = sys.argv[1], [int(s) for s in sys.argv[2:]]
pics = []
for s in sizes:
    mask = bytes((s + 31) // 32 * 4 * s)
    head = struct.pack('<IiiHHIIiiII', 40, s, s * 2, 1, 32, 0, s * s * 4 + len(mask), 0, 0, 0, 0)
    pics.append((s, head + open('%s/%d.bgra' % (w, s), 'rb').read() + mask))
pics.append((256, open(w + '/256.png', 'rb').read()))
at = 6 + 16 * len(pics)
with open('windows.ico', 'wb') as f:
    f.write(struct.pack('<HHH', 0, 1, len(pics)))
    for s, d in pics:
        f.write(struct.pack('<BBBBHHII', s & 255, s & 255, 0, 0, 1, 32, len(d), at))
        at += len(d)
    for s, d in pics:
        f.write(d)
PY
