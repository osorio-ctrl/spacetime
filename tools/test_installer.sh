#!/usr/bin/env bash
# Dedicated x86_64 emulator with a single ADB connection. Uses only test builds.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/channel-test
mkdir -p "$out"
export ST_VERSION_CODE=4
./gradlew -PemulatorTest :app:assembleDebug
cp app/build/outputs/apk/debug/app-debug.apk "$out/Spacetime.apk"
python3 tools/channel.py "$out/Spacetime.apk" 4 "$(git rev-parse HEAD)"
export ST_VERSION_CODE=3
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell run-as org.spacetime mkdir -p files/channel
for item in version.txt Spacetime.apk; do
    adb shell -T run-as org.spacetime "tee files/channel/$item" < "$out/$item" >/dev/null
done
snapshot() {
    adb shell dumpsys package org.spacetime | grep -E 'versionCode=|firstInstallTime=|userId='
}
snapshot > "$out/before"
grep -q 'versionCode=3 ' "$out/before"
echo 'Approve the Android source and installation dialogs on the dedicated test emulator.'
for attempt in 1 2; do
    # Android may kill the instrumentation when the permission or package changes.
    adb shell am instrument -w -e update yes org.spacetime.test/org.spacetime.OrbitProbe || true
    sleep 6
    snapshot > "$out/after"
    if grep -q 'versionCode=4 ' "$out/after"; then break; fi
done
cat "$out/before" "$out/after"
grep -q 'versionCode=4 ' "$out/after"
diff <(grep -v 'versionCode=' "$out/before") <(grep -v 'versionCode=' "$out/after")
adb shell run-as org.spacetime rm -f files/channel/version.txt files/channel/Spacetime.apk
