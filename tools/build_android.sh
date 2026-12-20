#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${ANDROID_HOME:?Set ANDROID_HOME to the Android SDK root}"
case "${1:-debug}" in
    debug) task=assembleDebug; variant=debug ;;
    release)
        : "${ST_KEYSTORE:?Absolute path to the PKCS12 signing keystore}"
        : "${ST_STORE_PASSWORD:?Set the signing password}"
        task=assembleRelease; variant=release ;;
    *) echo "Usage: $0 [debug|release]" >&2; exit 2 ;;
esac
./gradlew ":app:$task"
python3 tools/check_apk.py "app/build/outputs/apk/$variant/app-$variant.apk"
