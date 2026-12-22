#!/bin/sh
# Makes "build/native/Ridge Racer.app": the game for macOS with its data (rrdata.bin, made from your own
# disc) inside. Saves and settings go to ~/Library/Application Support/Ridge Racer.
#
#   native/package_app.sh [--no-build]
#   native/package_app.sh --bare TABLES
#
#   --bare TABLES   the app for the builder (builder/build.sh), in build/native/bare-macos: for Apple silicon and
#                   Intel, with nothing of the disc in it. TABLES is the folder tools/liftdata.py --tables made
set -e
cd "$(dirname "$0")/.."
out=build/native/macos bare=""
app="build/native/Ridge Racer.app"
if [ "$1" = --bare ]; then
    bare=$(cd "$2" && pwd) out=build/native/bare-macos
    app="$out/Ridge Racer.app"
    for a in arm64 x86_64; do
        cmake -S native -B $out/$a -G Ninja -DCMAKE_OSX_ARCHITECTURES=$a -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
            "-DRR_TABLES_DIR=$bare"
        cmake --build $out/$a --target ridgeracer
        strip -S -x -o $out/$a/stripped $out/$a/ridgeracer
    done
    lipo -create $out/arm64/stripped $out/x86_64/stripped -output $out/ridgeracer
else
    [ "$1" = --no-build ] || native/build.sh macos
    for f in ridgeracer rrdata.bin; do
        [ -f "$out/$f" ] || { echo "package_app.sh: $out/$f is missing: run native/build.sh macos" >&2; exit 1; }
    done
fi
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp "$out/ridgeracer" "$app/Contents/MacOS/ridgeracer"
# (a clone takes no room where the disk can make one)
[ -n "$bare" ] || cp -c "$out/rrdata.bin" "$app/Contents/Resources/rrdata.bin" 2>/dev/null ||
    cp "$out/rrdata.bin" "$app/Contents/Resources/rrdata.bin"
cp native/icon/macos.icns "$app/Contents/Resources/icon.icns"
cat > "$app/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>Ridge Racer</string>
    <key>CFBundleDisplayName</key><string>Ridge Racer</string>
    <key>CFBundleIdentifier</key><string>com.strutb.ridgeracer</string>
    <key>CFBundleExecutable</key><string>ridgeracer</string>
    <key>CFBundleIconFile</key><string>icon</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>1.0</string>
    <key>CFBundleVersion</key><string>1</string>
    <key>LSMinimumSystemVersion</key><string>12.0</string>
    <key>LSApplicationCategoryType</key><string>public.app-category.racing-games</string>
    <key>NSHighResolutionCapable</key><true/>
    <key>NSLocalNetworkUsageDescription</key><string>Finds other players of Ridge Racer nearby.</string>
    <key>GCSupportsControllerUserInteraction</key><true/>
</dict>
</plist>
EOF
codesign --force --sign - "$app"
echo "packaged $app"
