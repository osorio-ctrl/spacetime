#!/usr/bin/env bash
# Use a single unlocked x86-64 test emulator. The first tap uses Android input injection.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/menu-probe
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-16}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e menu yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Menu sequence saved' "$out/result.log"
phases=(initial home worlds system planet controls paused faster earth lab visit return weather climate event atlas cmb)
for phase in "${phases[@]}"; do
    adb exec-out run-as org.spacetime cat "files/menu-$phase.png" > "$out/menu-$phase.png"
    test -s "$out/menu-$phase.png"
done
printf 'Inspect %s Android captures in %s. Command delivery does not validate the image.\n' "${#phases[@]}" "$out"
