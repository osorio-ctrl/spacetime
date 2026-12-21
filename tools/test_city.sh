#!/usr/bin/env bash
# Single unlocked x86-64 Android emulator. A flight is tested when packaged.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/city-probe
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-21}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e city yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'City sequence saved' "$out/result.log"
phases=(cities city-search city-aerial city-street)
if grep -q 'Drone site captured' "$out/result.log"; then
    phases+=(flights drone)
else
    grep -q 'drone test skipped' "$out/result.log"
    echo "Drone check skipped. The APK does not contain flights.tsv." >&2
fi
for phase in "${phases[@]}"; do
    adb exec-out run-as org.spacetime cat "files/menu-$phase.png" > "$out/menu-$phase.png"
    [[ "$(od -An -tx1 -N8 "$out/menu-$phase.png" | tr -d "[:space:]")" == 89504e470d0a1a0a ]]
done
printf 'Inspect %s Android captures in %s. Command delivery does not validate the image.\n' "${#phases[@]}" "$out"
