#!/bin/sh
# Makes "build/native/Ridge Racer.app": the game for macOS with its data (rrdata.bin, made from your own
# disc) inside. Saves and settings go to ~/Library/Application Support/Ridge Racer.
#
#   native/package_app.sh [--no-build]
set -e
cd "$(dirname "$0")/.."
[ "$1" = --no-build ] || native/build.sh macos
out=build/native/macos
app="build/native/Ridge Racer.app"
for f in ridgeracer rrdata.bin; do
    [ -f "$out/$f" ] || { echo "package_app.sh: $out/$f is missing: run native/build.sh macos" >&2; exit 1; }
done
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp "$out/ridgeracer" "$app/Contents/MacOS/ridgeracer"
# (a clone takes no room where the disk can make one)
cp -c "$out/rrdata.bin" "$app/Contents/Resources/rrdata.bin" 2>/dev/null ||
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
