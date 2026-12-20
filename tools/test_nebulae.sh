#!/usr/bin/env bash
# Use a single unlocked x86-64 test emulator.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/nebulae-probe
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-18}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e nebulae yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Nebulae sequence saved' "$out/result.log"
phases=(nebulae nebula-1 nebula-2 nebula-3 nebula-4 nebula-5)
for phase in "${phases[@]}"; do
    adb exec-out run-as org.spacetime cat "files/menu-$phase.png" > "$out/menu-$phase.png"
    [[ "$(od -An -tx1 -N8 "$out/menu-$phase.png" | tr -d "[:space:]")" == 89504e470d0a1a0a ]]
done
printf 'Inspect %s Android captures in %s. Command delivery does not validate the image.\n' "${#phases[@]}" "$out"
