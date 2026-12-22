#!/bin/sh
# Makes a picture for an app's icon: the two words of the game's own title one above the other, on white with the
# menus' red. This system's build of the game draws them, which has to be there with its rrdata.bin
# (native/build.sh). Nothing of it is kept in the source.
#
#   native/tools/appicon.sh OUT.png SIZE
set -e
[ $# = 2 ] || { echo "usage: appicon.sh OUT.png SIZE" >&2; exit 2; }
out=$1 size=$2
root=$(cd "$(dirname "$0")/../.." && pwd)
case $(uname -s) in
    Darwin) here=macos ;;
    *) here=linux ;;
esac
game=$root/build/native/$here/ridgeracer
[ -x "$game" ] && [ -f "$(dirname "$game")/rrdata.bin" ] ||
    { echo "appicon.sh: needs $game and its rrdata.bin: run native/build.sh" >&2; exit 1; }
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
# past the first pictures to the title, before its line of text has come up
RR_SAVEDIR=$w RR_SCALE=8 RR_PRESS="500-505:SELECT 800-805:START" \
    "$game" --headless --fast --window 2400x1104 --screenshot 900 "$w/title.png" 2> "$w/log" ||
    { cat "$w/log" >&2; exit 1; }
# the words' places in a title 1200 wide; the light pattern behind them is made white
"${FFMPEG:-ffmpeg}" -v error -y -i "$w/title.png" -f lavfi -i "color=white:s=1200x1200" -filter_complex "
    [0]scale=4800:-1:flags=lanczos,format=rgb24,curves=all='0/0 0.5/0.5 0.86/1 1/1',split[a][b];
    [a]crop=1660:440:672:612,drawbox=1600:240:60:200:white:fill,drawbox=0:262:58:62:white:fill,scale=1038:-1:flags=lanczos[ridge];
    [b]crop=1808:440:2280:612,drawbox=0:0:44:200:white:fill,drawbox=1680:256:90:56:white:fill,scale=1130:-1:flags=lanczos[racer];
    [1]format=rgb24,drawbox=0:990:1200:210:0xc41212:fill[c];
    [c][ridge]overlay=35:225[d];
    [d][racer]overlay=35:575,scale=$size:$size:flags=lanczos,format=rgb24" -frames:v 1 "$out"
