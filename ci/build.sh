#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
app="$work/D1Smoke.app"
mkdir -p "$app/Frameworks" dist
frameworks=(-framework UIKit -framework Foundation -framework CoreFoundation -framework CoreGraphics -framework QuartzCore -framework UniformTypeIdentifiers)
lib() {
  local sdk=$1 triple=$2 output=$3
  xcrun --sdk "$sdk" clang -target "$triple" -isysroot "$(xcrun --sdk "$sdk" --show-sdk-path)" \
    -fobjc-arc -fblocks -O2 -fvisibility=hidden -DFN_DEVICE_LAB=1 -Wno-deprecated-declarations \
    -dynamiclib -Wl,-install_name,@rpath/fanqiefn.dylib Original/*.m "${frameworks[@]}" -o "$output"
}
for arch in arm64 arm64e; do
  lib iphoneos "${arch}-apple-ios15.0" "$work/$arch.dylib"
  xcrun nm -gU "$work/$arch.dylib" > "$work/$arch.exports"
  python3 - "$work/$arch.exports" <<'PY'
from pathlib import Path
import sys
exports={line.split()[-1] for line in Path(sys.argv[1]).read_text().splitlines() if line.strip()}
required={'_FNConnectSettings','_FNReadSettings','_FNReadGlassMode','_FNMakeSettings','_FNBindBottomTabs'}
if not required <= exports: raise SystemExit('Missing API: '+str(required-exports))
PY
done
xcrun lipo -create "$work/arm64.dylib" "$work/arm64e.dylib" -output dist/fanqiefn.dylib
xcrun lipo dist/fanqiefn.dylib -verify_arch arm64 arm64e
xcrun dwarfdump --uuid dist/fanqiefn.dylib > dist/build.txt
shasum -a 256 dist/fanqiefn.dylib >> dist/build.txt
printf 'commit: %s\n' "${GITHUB_SHA:-local}" >> dist/build.txt
triple="$(uname -m)-apple-ios15.0-simulator"
lib iphonesimulator "$triple" "$app/Frameworks/fanqiefn.dylib"
xcrun --sdk iphonesimulator clang -target "$triple" -isysroot "$(xcrun --sdk iphonesimulator --show-sdk-path)" \
  -fobjc-arc -fblocks -x objective-c ci/Smoke.objc -x none "$app/Frameworks/fanqiefn.dylib" \
  -Wl,-rpath,@executable_path/Frameworks "${frameworks[@]}" -o "$app/D1Smoke"
cp ci/Info.plist "$app/Info.plist"
codesign --force --sign - "$app/Frameworks/fanqiefn.dylib"
codesign --force --sign - "$app"
sim=$(python3 - <<'PY'
import json,subprocess
r=json.loads(subprocess.check_output(['xcrun','simctl','list','devices','available','-j']))['devices']
for runtime in sorted(r,reverse=True):
    if '.iOS-' not in runtime: continue
    for device in r[runtime]:
        if device['name'].startswith('iPhone') and device['state']=='Shutdown':
            print(device['udid']);raise SystemExit(0)
raise SystemExit('No available iPhone simulator on runner')
PY
)
xcrun simctl bootstatus "$sim" -b
bundle=local.fanqiefn.d1smoke
xcrun simctl install "$sim" "$app"
data=$(xcrun simctl get_app_container "$sim" "$bundle" data)
run_check() {
local report="$data/Documents/$1" expected="$2"
shift 2
if [[ -f "$report" ]]; then echo 'Use a clean test simulator'; exit 1; fi
xcrun simctl launch --terminate-running-process "$sim" "$bundle" "$@"
python3 - "$report" "$expected" <<'PY'
from pathlib import Path
import time,sys
p=Path(sys.argv[1])
for _ in range(60):
    if p.is_file():break
    time.sleep(1)
if not p.is_file():raise SystemExit('No smoke result: inspect simulator logs')
result=p.read_text();print(result)
if result!=sys.argv[2]:raise SystemExit(1)
with open('dist/build.txt','a') as out:print('Simulator only:',result,file=out)
PY
}
run_check check.txt 'PASS D4 entry menu 3-modes restore welfare'
run_check loose.txt 'PASS D4 standalone 3-modes restore detach' -LooseBar
