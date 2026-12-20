#!/usr/bin/env bash
# Use a dedicated test emulator with no personal data and a single ADB connection.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/android-gestures
mkdir -p "$out"
export ST_VERSION_CODE=3
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.txt"
grep -q 'Five captures saved' "$out/result.txt"
for image in initial no-grid solar earth pinch; do
    adb exec-out run-as org.spacetime cat "files/$image.png" > "$out/$image.png"
    test -s "$out/$image.png"
done
printf 'Inspect the five PNG files in %s\n' "$out"
