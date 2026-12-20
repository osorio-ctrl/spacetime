#!/usr/bin/env bash
# Run on a dedicated, unlocked Android 11 x86-64 emulator.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/evolution-probe
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-14}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e evolution yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Evolution sequence saved' "$out/result.log"
for phase in rain aggregate binary holes rings; do
    adb exec-out run-as org.spacetime cat "files/$phase.png" > "$out/$phase.png"
    test -s "$out/$phase.png"
done
