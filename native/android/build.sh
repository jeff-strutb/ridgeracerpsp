#!/bin/sh
# Builds the game for Android 10 and later, its data inside the one APK: no Gradle, only the SDK's tools.
#
#   native/android/build.sh [--x86_64] [--no-media] [--install [--device SERIAL]]
#
#   --x86_64       for x86_64 devices and emulators as well as arm64
#   --no-media     without music and movies
#   --install      put it on the connected phone with adb (its saves stay)
#
# The result is build/native/android/ridgeracer.apk. The disc is converted once: an rrdata.bin made by
# native/build.sh is taken from there, and the icon needs that build too.
#
# Needs the Android SDK (ANDROID_HOME, or ~/Library/Android/sdk, or ~/Android/Sdk) with a platform of 35 or later and
# its build tools, the NDK (ANDROID_NDK_HOME, or the newest in the SDK's ndk folder), a JDK, CMake, Ninja, Python 3.
#
# The APK is signed with a key made once in build/native/android-key. Android takes an update only from the same key.
# To use your own: RR_KEYSTORE (the file), RR_KEY_ALIAS and RR_KEY_PASS (the password).
set -e
cd "$(dirname "$0")/../.."
fail() { echo "android/build.sh: $*" >&2; exit 1; }
min_sdk=29 target_sdk=35 version=1.0
abis=arm64-v8a install="" device="" no_media=OFF out=build/native/android
while [ $# -gt 0 ]; do
    case $1 in
        --x86_64) abis="arm64-v8a x86_64" ;;
        --no-media) no_media=ON ;;
        --install) install=1 ;;
        --device) [ $# -gt 1 ] || fail "--device needs a SERIAL"; device=$2; shift ;;
        *) echo "android/build.sh: unknown argument $1" >&2; exit 2 ;;
    esac
    shift
done

# ---- the tools ----
newest() { for f in "$@"; do [ ! -e "$f" ] || echo "$f"; done | sort -V | tail -1; }
sdk=$ANDROID_HOME
for d in "$HOME/Library/Android/sdk" "$HOME/Android/Sdk"; do
    [ -n "$sdk" ] || [ ! -d "$d" ] || sdk=$d
done
[ -d "$sdk" ] || fail "no Android SDK: set ANDROID_HOME"
ndk=${ANDROID_NDK_HOME:-$(newest "$sdk"/ndk/*)}
[ -f "$ndk/build/cmake/android.toolchain.cmake" ] || fail "no NDK: set ANDROID_NDK_HOME"
tools=$(newest "$sdk"/build-tools/*)
[ -x "$tools/aapt2" ] || fail "no build tools in $sdk"
jar=$(newest "$sdk"/platforms/android-[0-9]*)/android.jar
[ -f "$jar" ] || fail "no platform in $sdk"
command -v javac > /dev/null || fail "no javac: a JDK is needed"
strip=$(newest "$ndk"/toolchains/llvm/prebuilt/*/bin/llvm-strip)
export JAVA_TOOL_OPTIONS=""
unset JAVA_TOOL_OPTIONS

# ---- the program and its data ----
data=""
for d in macos linux; do
    [ -n "$data" ] || [ $no_media = ON ] || [ ! -f build/native/$d/rrdata.bin ] || data=$PWD/build/native/$d/rrdata.bin
done
w=$out/apk
rm -rf "$w"
mkdir -p "$w/files" "$w/classes"
for abi in $abis; do
    cmake -S native -B "$out/$abi" -G Ninja "-DCMAKE_TOOLCHAIN_FILE=$ndk/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI="$abi" -DANDROID_PLATFORM=android-$min_sdk -DANDROID_STL=none \
        -DRR_NO_MEDIA=$no_media > "$out/$abi.log" || { cat "$out/$abi.log" >&2; exit 1; }
    cmake --build "$out/$abi" --target ridgeracer
    mkdir -p "$w/files/lib/$abi"
    "$strip" --strip-unneeded -o "$w/files/lib/$abi/libridgeracer.so" "$out/$abi/libridgeracer.so"
done
if [ -z "$data" ]; then
    cmake --build "$out/arm64-v8a" --target rrdata
    data=$PWD/$out/arm64-v8a/rrdata.bin
fi

# ---- the activity ----
javac --release 11 -Xlint:all,-options -Werror -cp "$jar" -d "$w/classes" \
    native/android/java/com/strutb/ridgeracer/GameActivity.java
find "$w/classes" -name '*.class' -exec "$tools/d8" --release --min-api $min_sdk --lib "$jar" --output "$w/files" {} +

# ---- the icon: the picture in the middle of white, where every shape of icon leaves it whole ----
icon=$out/icon.png res="" icons=""
if [ -f "$icon" ] || native/tools/appicon.sh "$icon" 432; then
    mkdir -p "$w/icon/drawable-nodpi" "$w/icon/mipmap-anydpi"
    cp "$icon" "$w/icon/drawable-nodpi/title.png"
    cat > "$w/icon/mipmap-anydpi/icon.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@android:color/white"/>
    <foreground><inset android:drawable="@drawable/title" android:inset="17%"/></foreground>
</adaptive-icon>
XML
    "$tools/aapt2" compile --dir "$w/icon" -o "$w/icon.zip"
    icons=$w/icon.zip
else
    echo "android/build.sh: the app has no icon" >&2
fi

# ---- the package ----
"$tools/aapt2" compile --dir native/android/res -o "$w/res.zip"
manifest=$w/AndroidManifest.xml
if [ -n "$icons" ]; then
    sed 's|android:label="Ridge Racer"|& android:icon="@mipmap/icon"|' native/android/AndroidManifest.xml > "$manifest"
else
    cp native/android/AndroidManifest.xml "$manifest"
fi
# shellcheck disable=SC2086
"$tools/aapt2" link -I "$jar" --manifest "$manifest" --min-sdk-version $min_sdk --target-sdk-version $target_sdk \
    --version-code "$(git rev-list --count HEAD 2> /dev/null || echo 1)" --version-name $version \
    -o "$w/base.apk" "$w/res.zip" $icons
"$tools/zipalign" -f 4 "$w/base.apk" "$w/unsigned.apk"
# The data and the program lie in the package as they are, each at the start of a page of 16 KB: they are used from
# there. The data goes in here and not with zip and zipalign, which would write its two gigabytes twice more.
python3 - "$w/unsigned.apk" "$w/files" "$data" <<'PY'
import os, shutil, struct, sys, zipfile
apk, files, data = sys.argv[1:]
PAGE = 16384
def add(z, path, name, stored):
    i = zipfile.ZipInfo(name, (2006, 2, 14, 0, 0, 0))
    i.external_attr = 0o644 << 16
    i.file_size = os.path.getsize(path)
    if stored:                          # the padding is a field that Android's own tools know
        at = z.fp.seek(0, 2) + 30 + len(name) + 6
        i.extra = struct.pack('<HHH', 0xD935, 2 + -at % PAGE, PAGE) + bytes(-at % PAGE)
    else:
        i.compress_type = zipfile.ZIP_DEFLATED
    with open(path, 'rb') as f, z.open(i, 'w') as o:
        shutil.copyfileobj(f, o, 1 << 24)
    if stored and z.getinfo(name).header_offset + 30 + len(name) + len(i.extra) & PAGE - 1:
        sys.exit('android/build.sh: %s is not at the start of a page' % name)
with zipfile.ZipFile(apk, 'a') as z:
    for folder, _, names in sorted(os.walk(files)):
        for n in sorted(names):
            p = os.path.join(folder, n)
            add(z, p, os.path.relpath(p, files), n.endswith('.so'))
    add(z, data, 'assets/rrdata.bin', True)
PY
"$tools/zipalign" -c -P 16 4 "$w/unsigned.apk" || fail "the package is not aligned"

# ---- signing ----
if [ -n "$RR_KEYSTORE" ]; then
    [ -n "$RR_KEY_ALIAS" ] && [ -n "$RR_KEY_PASS" ] || fail "RR_KEYSTORE needs RR_KEY_ALIAS and RR_KEY_PASS"
    key=$RR_KEYSTORE alias=$RR_KEY_ALIAS
else
    key=build/native/android-key/ridgeracer.p12 alias=ridgeracer RR_KEY_PASS=ridgeracer
    if [ ! -f "$key" ]; then
        mkdir -p "$(dirname "$key")"
        keytool -genkeypair -keystore "$key" -storetype PKCS12 -storepass "$RR_KEY_PASS" -alias $alias -keyalg RSA \
            -keysize 3072 -validity 18250 -dname "CN=Ridge Racer" > "$out/key.log" 2>&1 || { cat "$out/key.log" >&2; exit 1; }
    fi
fi
export RR_KEY_PASS
apk=$out/ridgeracer.apk
# (what Java itself has to say of the SDK's tool is left out)
signer() { java --enable-native-access=ALL-UNNAMED -Xmx1g -jar "$tools/lib/apksigner.jar" "$@"; }
signer sign --ks "$key" --ks-key-alias "$alias" --ks-pass env:RR_KEY_PASS --v1-signing-enabled false \
    --v2-signing-enabled true --v3-signing-enabled true --v4-signing-enabled false \
    --alignment-preserved true --in "$w/unsigned.apk" --out "$apk"
rm "$w/unsigned.apk"
signer verify "$apk" || fail "the package's signature does not hold"
"$tools/zipalign" -c -P 16 4 "$apk" || fail "the signed package is not aligned"
size=$(wc -c < "$apk")
[ "$size" -lt 4294967296 ] || fail "the package has $size bytes: Android takes less than 4 GB"
echo "built $apk"

# ---- onto the phone ----
[ -n "$install" ] || exit 0
adb=$sdk/platform-tools/adb
[ -x "$adb" ] || adb=adb
"$adb" ${device:+-s "$device"} install --no-incremental -r "$PWD/$apk"
