#!/usr/bin/env bash
# Run with a single unlocked x86-64 emulator. Use --quick for skies 1, 3 and 5.
set -euo pipefail
cd "$(dirname "$0")/.."
case "${1:-}" in
    "")
        mode=yes
        out=build/skies-probe
        phases=(skies sky-1 sky-2 sky-3 sky-4 sky-5 sky-mars)
        ;;
    --quick)
        mode=quick
        out=build/skies-quick-probe
        phases=(skies sky-1 sky-3 sky-5)
        ;;
    *) echo "Usage: $0 [--quick]" >&2; exit 2 ;;
esac
mkdir -p "$out"
export ST_VERSION_CODE="${ST_VERSION_CODE:-20}"
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell wm dismiss-keyguard
adb shell am instrument -w -e skies "$mode" org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Skies sequence saved' "$out/result.log"
for phase in "${phases[@]}"; do
    adb exec-out run-as org.spacetime cat "files/menu-$phase.png" > "$out/menu-$phase.png"
    [[ "$(od -An -tx1 -N8 "$out/menu-$phase.png" | tr -d "[:space:]")" == 89504e470d0a1a0a ]]
done
printf 'Inspect %s Android captures in %s. Command delivery does not validate the image.\n' "${#phases[@]}" "$out"
