#!/usr/bin/env bash
# Run only against an unlocked, dedicated x86-64 emulator.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/impact-probe
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-7}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e impact yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Impact sequence saved' "$out/result.log"
for phase in initial 10 9 8 approach contact ejecta day night restored; do
    adb exec-out run-as org.spacetime cat "files/impact-$phase.png" > "$out/impact-$phase.png"
    test -s "$out/impact-$phase.png"
done
printf 'Inspect the 10 screenshots in %s. Capture names represent requested phases, not event detection.\n' "$out"
