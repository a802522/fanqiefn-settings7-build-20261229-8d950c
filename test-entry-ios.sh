#!/bin/sh
# Only installs the independent test app, never the host or a tweak.
set -eu
cd "$(dirname "$0")"
case "${1:-}" in ''|-SettingsOnly) ;; *) echo 'Usage: sh test-entry-ios.sh [-SettingsOnly]' >&2; exit 2;; esac
sdk=$(xcrun --sdk iphonesimulator --show-sdk-path)
arch=$(uname -m)
work=$(mktemp -d)
app="$work/FNEntryLab.app"
mkdir "$app"
cat > "$app/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleIdentifier</key><string>local.fanqiefn.entrylab</string>
<key>CFBundleExecutable</key><string>FNEntryLab</string>
<key>CFBundleName</key><string>入口验收</string>
<key>CFBundleVersion</key><string>1</string>
<key>CFBundleShortVersionString</key><string>1.0</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>MinimumOSVersion</key><string>15.0</string>
<key>UIDeviceFamily</key><array><integer>1</integer></array>
<key>UILaunchScreen</key><dict/>
</dict></plist>
PLIST
xcrun --sdk iphonesimulator clang -target "$arch-apple-ios15.0-simulator" -isysroot "$sdk" \
    -fobjc-arc -fblocks -x objective-c Original/*.m tests/entry-demo.objc \
    -framework UIKit -framework Foundation -framework CoreFoundation -framework QuartzCore \
    -framework CoreGraphics -framework UniformTypeIdentifiers -o "$app/FNEntryLab"
codesign --force --sign - "$app"
xcrun simctl install booted "$app"
xcrun simctl launch --terminate-running-process booted local.fanqiefn.entrylab "$@"
printf 'Simulator app: %s\n' "$app"
