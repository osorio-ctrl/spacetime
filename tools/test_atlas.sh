#!/usr/bin/env bash
# Use one unlocked Android device. --no-install reuses both installed test APKs.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/atlas-probe
mkdir -p "$out"
case "${1:-}" in
    "")
        export ST_VERSION_CODE="${ST_VERSION_CODE:-24}"
        ./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
        adb install -r app/build/outputs/apk/debug/app-debug.apk
        adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
        ;;
    --no-install) ;;
    *) echo "Usage: $0 [--no-install]" >&2; exit 2 ;;
esac
adb shell wm dismiss-keyguard
adb shell am instrument -w -e atlas yes org.spacetime.test/org.spacetime.OrbitProbe | tee "$out/result.log"
grep -q 'Atlas sequence saved' "$out/result.log"
phases=(atlas-start atlas-home atlas-free atlas-earth atlas-zoom-in atlas-zoom-out atlas-saturn atlas-galaxy atlas-nebula atlas-encounters)
for phase in "${phases[@]}"; do
    adb exec-out run-as org.spacetime cat "files/menu-$phase.png" > "$out/menu-$phase.png"
    [[ "$(od -An -tx1 -N8 "$out/menu-$phase.png" | tr -d "[:space:]")" == 89504e470d0a1a0a ]]
done
printf 'Inspect %s Android captures in %s. Command delivery does not validate the image.\n' "${#phases[@]}" "$out"
