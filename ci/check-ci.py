from pathlib import Path
import plistlib, re
root=Path(__file__).resolve().parents[1]
def text(name):return (root/name).read_text()
code=text('Original/FNDeviceLab.h'); build=text('ci/build.sh'); smoke=text('ci/Smoke.objc')
workflow=text('.github/workflows/iphone.yml')
assert '#import "FNDeviceLab.h"' in text('Original/FNConfigFileOperation.m')
assert '#if FN_DEVICE_LAB' in code and '__attribute__((constructor))' in code
assert '-DFN_DEVICE_LAB=1' in build and '-DFN_DEVICE_LAB=1' in text('Makefile')
assert 'fn.device.entry' in smoke and 'fn.device.entry' in code
assert 'FNConnectSettings(' not in smoke and 'FNBindBottomTabs(' not in smoke and 'FNMakeSettings(' not in smoke
assert 'fnLabBind(window)' in code and 'FNBindBottomTabs(tabs,slots)' in code
assert 'slots containsObject:' in code and 'slot==NSNotFound' in code
assert '底栏未连接，仅预览' in code and '标准底栏已连接' in code
assert 'D1 · 标准底栏已连接' in smoke and 'PASS D1 entry menu 3-modes restore' in smoke and 'PASS D1 entry menu 3-modes restore' in build
assert 'lib iphonesimulator' in build and 'lib iphoneos' in build
assert 'ci/Smoke.objc -x none "$app/Frameworks/fanqiefn.dylib"' in build
assert 'verify_arch arm64 arm64e' in build and workflow.index('run: bash ci/build.sh')<workflow.index('actions/upload-artifact')
info=plistlib.loads((root/'ci/Info.plist').read_bytes())
assert 'bundle='+info['CFBundleIdentifier'] in build
assert '"$app/'+info['CFBundleExecutable']+'"' in build
for snippet in re.findall(r"<<'PY'\n(.*?)\nPY\n",build,re.S):compile(snippet,'build.sh','exec')
print('D1 static checks OK: opt-in startup, separate smoke host, bundle, dual target, artifact gate')
