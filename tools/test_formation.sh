#!/usr/bin/env bash
# One unlocked x86_64 Android test emulator. Wait for system startup to finish.
set -euo pipefail
cd "$(dirname "$0")/.."
export ST_VERSION_CODE=5
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
out=build/formation-probe
mkdir -p "$out"
adb shell am instrument -w -e formation yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Formation sequence saved' "$out/result.log"
for shot in cloud formation{1..7} return; do
    adb exec-out run-as org.spacetime cat "files/$shot.png" > "$out/$shot.png"
    test -s "$out/$shot.png"
done
printf 'Inspect the nine device screenshots in %s\n' "$out"
