#!/usr/bin/env bash
# Use a single unlocked x86-64 test emulator. The first tap uses Android input injection.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/terrain-probe
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-16}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e terrain yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Terrain sequence saved' "$out/result.log"
phases=(explore orbital horizon terrain-impact terrain-return frontier desert green records)
for phase in "${phases[@]}"; do
    adb exec-out run-as org.spacetime cat "files/menu-$phase.png" > "$out/menu-$phase.png"
    test -s "$out/menu-$phase.png"
done
printf 'Inspect %s Android captures in %s. Command delivery does not validate the image.\n' "${#phases[@]}" "$out"
