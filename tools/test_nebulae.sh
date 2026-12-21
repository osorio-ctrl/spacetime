#!/usr/bin/env bash
# Use a single unlocked x86-64 test emulator. Pass --extended for 0.1.19.
set -euo pipefail
cd "$(dirname "$0")/.."
case "${1:-}" in
    "")
        mode=yes
        out=build/nebulae-probe
        version=18
        phases=(nebulae nebula-1 nebula-2 nebula-3 nebula-4 nebula-5)
        ;;
    --hand)
        mode=hand
        out=build/hand-probe
        version=19
        phases=(hand nebula-15)
        ;;
    --extended)
        mode=extended
        out=build/nebulae-extended-probe
        version=19
        phases=(nebulae-extended nebula-15 nebula-6 nebula-7 nebula-8 nebula-13 cosmic-tour cosmos-4 cosmos-5)
        ;;
    *) echo "Usage: $0 [--extended|--hand]" >&2; exit 2 ;;
esac
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-$version}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e nebulae "$mode" org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Nebulae sequence saved' "$out/result.log"
for phase in "${phases[@]}"; do
    adb exec-out run-as org.spacetime cat "files/menu-$phase.png" > "$out/menu-$phase.png"
    [[ "$(od -An -tx1 -N8 "$out/menu-$phase.png" | tr -d "[:space:]")" == 89504e470d0a1a0a ]]
done
printf 'Inspect %s Android captures in %s. Command delivery does not validate the image.\n' "${#phases[@]}" "$out"
