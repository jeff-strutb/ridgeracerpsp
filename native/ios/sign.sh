#!/bin/sh
# Signs an app with a certificate and a profile this Mac already has: a profile for BUNDLE, else one for any app.
# Changes nothing on the Mac or in the account. Exit status 3 when none fits, and the app is as it was.
#
#   native/ios/sign.sh APP BUNDLE
set -u
app=$1 bundle=$2
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
now=$(date -u +%Y-%m-%dT%H:%M:%SZ)
security find-identity -v -p codesigning 2>/dev/null | grep -v CSSMERR |
    grep -E '"(Apple|iPhone) (Development|Distribution|Developer):' | awk '{ print $2 }' > "$t/ids"

rank=9 id="" profile="" team=""
for f in "$HOME/Library/Developer/Xcode/UserData/Provisioning Profiles"/*.mobileprovision \
         "$HOME/Library/MobileDevice/Provisioning Profiles"/*.mobileprovision; do
    [ -f "$f" ] || continue
    security cms -D -i "$f" > "$t/p.plist" 2>/dev/null || continue
    plutil -extract Platform xml1 -o - "$t/p.plist" 2>/dev/null | grep -q '<string>iOS</string>' || continue
    exp=$(plutil -extract ExpirationDate raw -o - "$t/p.plist" 2>/dev/null) || continue
    [ "$exp" \> "$now" ] || continue
    appid=$(plutil -extract Entitlements.application-identifier raw -o - "$t/p.plist" 2>/dev/null) || continue
    case ${appid#*.} in
        "$bundle") r=0 ;;
        '*') r=1 ;;
        *) continue ;;
    esac
    # (the App Store's kind of profile names no devices and installs nowhere by itself)
    plutil -extract ProvisionedDevices raw -o - "$t/p.plist" > /dev/null 2>&1 ||
        plutil -extract ProvisionsAllDevices raw -o - "$t/p.plist" > /dev/null 2>&1 || continue
    [ $r -lt $rank ] || continue
    n=$(plutil -extract DeveloperCertificates raw -o - "$t/p.plist" 2>/dev/null) || continue
    i=0
    while [ "$i" -lt "$n" ]; do
        sha=$(plutil -extract DeveloperCertificates.$i raw -o - "$t/p.plist" | base64 -D | shasum | cut -c1-40 | tr a-f A-F)
        if grep -q "^$sha$" "$t/ids"; then
            id=$sha profile=$f rank=$r team=${appid%%.*}
            break
        fi
        i=$((i + 1))
    done
done
[ -n "$id" ] || exit 3

security cms -D -i "$profile" > "$t/p.plist" &&
    plutil -extract Entitlements xml1 -o "$t/ent.plist" "$t/p.plist" &&
    plutil -replace application-identifier -string "$team.$bundle" "$t/ent.plist" &&
    cp "$profile" "$app/embedded.mobileprovision" &&
    codesign --force --sign "$id" --entitlements "$t/ent.plist" --timestamp=none "$app" || exit 1
