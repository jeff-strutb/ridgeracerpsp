#!/bin/sh
# Builds the game for the iPhone and the iPad (iOS 16 and later), its data inside the app.
#
#   native/ios/build.sh [--sim] [--no-media] [--provision] [--install [--device ID]]
#   native/ios/build.sh --bare TABLES
#
#   --sim          for the Simulator of an Apple silicon Mac, in build/native/ios-sim
#   --no-media     without music and movies
#   --provision    let Xcode make what is missing for signing with your account: an app id, a profile, a
#                  certificate (RR_TEAM: the team's id; needs xcodegen). Without this option nothing changes there
#   --bare TABLES  the app for the builder (builder/build.sh), in build/native/bare-ios: unsigned, with nothing of the
#                  disc in it. TABLES is the folder tools/liftdata.py --tables made
#   --install      put it on the phone (devicectl's identifier or name; default: the first one paired)
#
# The result is "build/native/ios/Ridge Racer.app". It is signed with your own certificate when this Mac has a
# profile for com.strutb.ridgeracer or for any app, and is left unsigned otherwise. The disc is converted once: an
# rrdata.bin made by native/build.sh is taken from there.
set -e
cd "$(dirname "$0")/../.."
sdk=iphoneos platform=iPhoneOS out=build/native/ios install="" device="" no_media=OFF provision="" bare=""
while [ $# -gt 0 ]; do
    case $1 in
        --sim) sdk=iphonesimulator platform=iPhoneSimulator out=build/native/ios-sim ;;
        --no-media) no_media=ON ;;
        --provision) provision=1 ;;
        --bare) bare=$(cd "$2" && pwd) out=build/native/bare-ios; shift ;;
        --install) install=1 ;;
        --device) [ $# -gt 1 ] || { echo "ios/build.sh: --device needs an ID" >&2; exit 2; }; device=$2; shift ;;
        *) echo "ios/build.sh: unknown argument $1" >&2; exit 2 ;;
    esac
    shift
done
if [ -n "$install" ] && [ $sdk = iphonesimulator ]; then
    echo "ios/build.sh: --install is for a phone; a simulator takes the app with xcrun simctl install" >&2
    exit 2
fi
bundle=com.strutb.ridgeracer

# ---- the program and its data ----
data=""
if [ -f build/native/macos/rrdata.bin ] && [ $no_media = OFF ]; then
    data=$PWD/build/native/macos/rrdata.bin
fi
cmake -S native -B $out -G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=$sdk -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0 -DRR_NO_MEDIA=$no_media "-DRR_DATAFILE=$data" "-DRR_TABLES_DIR=$bare"
if [ -n "$bare" ]; then cmake --build $out --target ridgeracer; else cmake --build $out --target ridgeracer rrdata; fi

# ---- the app ----
app="$out/Ridge Racer.app"
rm -rf "$app"
mkdir -p "$app"
cp $out/ridgeracer "$app/ridgeracer"
xcrun strip -S -x "$app/ridgeracer"
# (a clone takes no room where the disk can make one)
[ -n "$bare" ] || cp -c $out/rrdata.bin "$app/rrdata.bin" 2>/dev/null || cp $out/rrdata.bin "$app/rrdata.bin"
sed -e "s/@PLATFORM@/$platform/" -e "s/@SDK@/$sdk/g" -e "s/@SDKVERSION@/$(xcrun --sdk $sdk --show-sdk-version)/" \
    native/ios/Info.plist.in > "$app/Info.plist"
printf 'APPL????' > "$app/PkgInfo"

# ---- the icon ----
icon=$out/Assets.xcassets/AppIcon.appiconset
mkdir -p $icon
cp native/icon/ios.png $icon/icon.png
printf '{ "info" : { "author" : "xcode", "version" : 1 } }\n' > $out/Assets.xcassets/Contents.json
printf '%s\n' '{ "images" : [ { "filename" : "icon.png", "idiom" : "universal", "platform" : "ios",' \
    '"size" : "1024x1024" } ], "info" : { "author" : "xcode", "version" : 1 } }' > $icon/Contents.json
# (whole paths: actool works in a process that other builds share, and that one is in a folder of its own)
xcrun actool "$PWD/$out/Assets.xcassets" --compile "$PWD/$app" --platform $sdk --minimum-deployment-target 16.0 \
    --app-icon AppIcon --target-device iphone --target-device ipad --output-partial-info-plist "$PWD/$out/icon.plist" \
    --errors --warnings --output-format human-readable-text > $out/actool.log || { cat $out/actool.log >&2; exit 1; }
/usr/libexec/PlistBuddy -c "Merge $out/icon.plist" "$app/Info.plist"
plutil -convert binary1 "$app/Info.plist"

# ---- signing ----
if [ -n "$bare" ]; then                 # (the builder's work)
    echo "built $app"
    exit 0
fi
if [ $sdk = iphonesimulator ]; then
    codesign --force --sign - "$app"
    echo "built $app"
    exit 0
fi
if [ -n "$provision" ]; then
    # Xcode signs only what it builds: an empty app with this one's name makes it get the profile
    [ -n "$RR_TEAM" ] || { echo "ios/build.sh: --provision needs RR_TEAM, your team's id" >&2; exit 2; }
    command -v xcodegen > /dev/null || { echo "ios/build.sh: --provision needs xcodegen" >&2; exit 1; }
    p=$out/provision
    mkdir -p $p
    echo 'int main(void) { return 0; }' > $p/main.c
    cat > $p/project.yml <<EOF
name: Provision
targets:
  Provision:
    type: application
    platform: iOS
    deploymentTarget: "16.0"
    sources: [main.c]
    settings:
      PRODUCT_BUNDLE_IDENTIFIER: $bundle
      DEVELOPMENT_TEAM: $RR_TEAM
      CODE_SIGN_STYLE: Automatic
      GENERATE_INFOPLIST_FILE: YES
EOF
    xcodegen generate --quiet --spec $p/project.yml --project $p
    xcodebuild -project $p/Provision.xcodeproj -scheme Provision -destination generic/platform=iOS \
        -derivedDataPath $p/derived -allowProvisioningUpdates -quiet build
fi
signed=0
native/ios/sign.sh "$app" $bundle || signed=$?
case $signed in
    0) echo "built $app, signed" ;;
    3) echo "built $app, not signed: this Mac has no certificate with a profile for it"
       [ -z "$install" ] || { echo "ios/build.sh: a phone takes only a signed app (see --provision)" >&2; exit 1; } ;;
    *) echo "ios/build.sh: signing failed" >&2; exit 1 ;;
esac

# ---- onto the phone ----
[ -n "$install" ] || exit 0
if [ -z "$device" ]; then
    xcrun devicectl list devices --json-output $out/devices.json > /dev/null
    device=$(python3 -c '
import json, sys
for d in json.load(open(sys.argv[1]))["result"]["devices"]:
    h = d.get("hardwareProperties", {})
    if h.get("platform") in ("iOS", "iPadOS") and h.get("reality") == "physical":
        print(d["identifier"])
        break' $out/devices.json)
fi
[ -n "$device" ] || { echo "ios/build.sh: no paired iPhone or iPad" >&2; exit 1; }
xcrun devicectl device install app --device "$device" "$app"
