#!/usr/bin/env bash
# Use a single unlocked x86-64 emulator for 0.1.22.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/evening-probe
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-22}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e evening yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Evening sequence saved' "$out/result.log"
phases=(evening sky-6 sky-7 sky-8 sky-9 sky-10 time-controls earth-moon)
for phase in "${phases[@]}"; do
    adb exec-out run-as org.spacetime cat "files/menu-$phase.png" > "$out/menu-$phase.png"
    [[ "$(od -An -tx1 -N8 "$out/menu-$phase.png" | tr -d "[:space:]")" == 89504e470d0a1a0a ]]
done
printf 'Inspect %s Android captures in %s. The day/night rate is not measured by this test.\n' "${#phases[@]}" "$out"
