#!/bin/sh
# builder/release.sh: build Ridge Racer Builder for macOS, Windows and Linux and publish it on the repository's GitHub
# Releases page as vVERSION.
#
#   builder/release.sh [--dry-run] [--no-build]
#
#   --dry-run    show the notes and the files, publish nothing
#   --no-build   publish what is in build/builder/dist already; it must be built from HEAD (build.sh writes the commit
#                to dist/REV): for files built and tried before the release
#
# VERSION: 1.04 unless set. The release is tagged at HEAD as it is when this starts, which must already be on GitHub.
# Running it again at the same version replaces the files of that release.
set -e
cd "$(dirname "$0")/.."
DRY='' BUILD=1
for a in "$@"; do
    case $a in
        --dry-run) DRY=1 ;;
        --no-build) BUILD='' ;;
        *) echo "release.sh: --dry-run or --no-build (got $a)" >&2; exit 2 ;;
    esac
done
VERSION=${VERSION:-1.04}
TAG=v$VERSION
DIST=build/builder/dist
MAC=RidgeRacerBuilder-$VERSION-macOS.zip
WIN=RidgeRacerBuilder-$VERSION-Windows.zip
LINUX=RidgeRacerBuilder-$VERSION-Linux-x86_64.AppImage
LINUX_ARM=RidgeRacerBuilder-$VERSION-Linux-arm64.AppImage

if [ -n "$(git status --porcelain -- builder native)" ]; then
    echo "release.sh: builder/ or native/ has uncommitted changes; commit them first" >&2
    [ -n "$DRY" ] || exit 1
fi
REV=$(git rev-parse HEAD)          # the commit checked here is the one tagged, whatever lands meanwhile
if [ -z "$DRY" ]; then
    git fetch -q origin
    git merge-base --is-ancestor "$REV" origin/main || { echo "release.sh: HEAD is not on origin/main; push it first" >&2; exit 1; }
    if [ -n "$BUILD" ]; then
        VERSION=$VERSION REV=$REV builder/build.sh
    fi
    [ "$(cat $DIST/REV 2> /dev/null)" = "$REV" ] && [ -f "$DIST/$MAC" ] && [ -f "$DIST/$WIN" ] && [ -f "$DIST/$LINUX" ] &&
        [ -f "$DIST/$LINUX_ARM" ] ||
        { echo "release.sh: the files in $DIST are not built from HEAD ($REV); build them first" >&2; exit 1; }
fi

NOTES=$(mktemp)
trap 'rm -f "$NOTES"' EXIT
cat > "$NOTES" <<NOTES_END
Ridge Racer Builder makes the native game of **Ridge Racer** (PSP, 2005) from your own copy of the disc: the decompilation's C, compiled for your device, with no emulator. On a Mac it builds for the Mac, for the iPhone and iPad, and for Android; on Windows, for Windows and Android; on Linux, x86-64 or ARM, for Linux on either processor and Android.

The game's data is copyrighted, so the builder does not include it. You choose an image of your disc; the builder checks it, converts its cars, courses, music and movies, and makes a game that runs on its own. None of the disc's program code is used, and the image is not needed once the build is done. Nothing else has to be installed: no compiler, no ffmpeg, no Android tools.

### Download
| | |
|---|---|
| **macOS** 12 or later, Apple silicon and Intel | \`$MAC\`. Unzip it and open Ridge Racer Builder. It is not notarized: if macOS refuses to open it, allow it in System Settings, Privacy & Security. |
| **Windows** 10 or later, 64-bit | \`$WIN\`. Unzip all of it and run \`RidgeRacerBuilder.exe\`; it needs the \`game\` folder beside it. It is not signed: if SmartScreen stops it, choose More info, then Run anyway. |
| **Linux** x86-64, glibc 2.31 or later, GTK 3 for the window | \`$LINUX\`. Make it executable and run it. Without a desktop: \`./$LINUX --disc DISC.iso --dest FOLDER --build\`. |
| **Linux** on 64-bit ARM, glibc 2.35 or later, GTK 3 for the window | \`$LINUX_ARM\`, used the same way. It has not been run on an ARM computer yet. |

### What it needs
| Your disc image | MD5 |
|---|---|
| Ridge Racer (USA) (En,Fr,De,Es,It), ULUS-10001, a plain \`.iso\` | \`ef89c58442f1c17ca3d060f0077d67b0\` |

Another dump of the same disc is taken too when the program on it is the original's. A compressed image (.cso, .chd) has to be expanded first. The European and Japanese discs are not supported.

A build takes about 2 GB, and up to 4 GB while it is made.

### What it makes
- **Mac:** \`Ridge Racer.app\`, for macOS 12 or later.
- **iPhone and iPad** (iOS 16 or later), from the Mac: \`Ridge Racer.ipa\`. When your Mac has Xcode signing (a certificate with a provisioning profile), it is signed with that, ready to install from Xcode or Apple Configurator. Otherwise the builder says so and you sign it yourself, for example with AltStore or Sideloadly.
- **Android** (10 or later, with Vulkan 1.1), from any of them: \`Ridge Racer.apk\`, one file for ARM (64-bit) and x86-64 devices, signed with a key made for you and kept on your computer. Builds from the same computer update an installed game and keep its saves.
- **Windows:** a folder, \`Ridge Racer\`, with \`Ridge Racer.exe\` in it. It draws with Direct3D 12, or 11 where that is missing.
- **Linux:** a folder, \`Ridge Racer\`, with the program and a launcher in it. It draws with Vulkan. Add to Applications puts it in your desktop's menu, where Steam's Add a Non-Steam Game finds it. The game for the other processor has that in its folder's name and is copied to the computer it is for.

Saves are in your own user folder, not with the game, so building again keeps them.

### The game
- 60 steps a second exactly, and pictures at your display's own rate, blended between the steps.
- Any window and any shape, at the window's own pixels; a wider window sees more of the course.
- The menus' lettering drawn anew in high resolution, in all five languages.
- The original movies, bit for bit; music, voices and sounds converted without loss.
- Network battle: races for two to four players on one local network, Mac, Windows, Linux, iPhone, iPad and Android together. It takes the place of the PSP's wireless battle.
- iPhones, iPads and Android phones near each other can race without a network: Apple's devices by direct Wi-Fi with each other, Android phones by Wi-Fi Direct, and any mix of them by Bluetooth, without pairing. The game takes the fastest way by itself. This has not been tried between two real phones yet.
- When the Wi-Fi drops in a race, phones near each other go on over Bluetooth. Each Android host has a Wi-Fi Direct network of its own, so several can play close by.
- The touch controls are smaller and drawn closer to the race's own display, and a tapped menu entry is chosen at once. A network race starts only when every player, the host too, has chosen Ready, and back leaves the lobby.
- The pause menu restarts or quits a race. In a network race the host's quit brings everybody back to the lobby.
- In a network race a guest's pause menu says Leave game, so that it is not taken for the host's Quit race.
- The other cars are drawn in full detail at any distance, in the mirror and in replays too.
- Hits, landings, drifts, nitro, rough ground and the start's wheel spin are felt in the controller, or in the phone when it is played by touch. The pause menu turns it off. It has not been tried with a real controller or phone yet.
- New in 1.04: the race's display fits the screen. Small windows and phones show it as large as the PSP did; on a larger screen the position, times, course map, mirror and speedometer take up less of the picture, down to a little over half.
- Keyboard and game controllers; touch controls on phones and tablets, held either way.
- A pause menu over anything (Escape, both sticks pressed in, or three fingers): change every control, full screen, a frame counter, back to the title.

What has not been tried yet is listed in the [README](https://github.com/jeff-strutb/ridgeracerpsp/blob/$REV/README.md#not-done).

Source: [builder/](https://github.com/jeff-strutb/ridgeracerpsp/tree/$REV/builder), [native/](https://github.com/jeff-strutb/ridgeracerpsp/tree/$REV/native). The builder contains FFmpeg's ATRAC3plus decoder, under the LGPL 2.1; its notice is in Licenses.txt in each download and in [builder/LICENSES.txt](https://github.com/jeff-strutb/ridgeracerpsp/blob/$REV/builder/LICENSES.txt).
NOTES_END

if [ -n "$DRY" ]; then
    cat "$NOTES"
    ls -la $DIST
    exit 0
fi
if gh release view "$TAG" > /dev/null 2>&1; then
    # the same version again: its tag moves to the source that these files are from
    git tag -f "$TAG" "$REV" > /dev/null
    git push -q -f origin "refs/tags/$TAG"
    gh release upload "$TAG" "$DIST/$MAC" "$DIST/$WIN" "$DIST/$LINUX" "$DIST/$LINUX_ARM" --clobber
    gh release edit "$TAG" --notes-file "$NOTES"
else
    gh release create "$TAG" "$DIST/$MAC" "$DIST/$WIN" "$DIST/$LINUX" "$DIST/$LINUX_ARM" --target "$REV" \
        --title "Ridge Racer Builder $VERSION" --notes-file "$NOTES"
fi
gh release view "$TAG" --json url -q .url
