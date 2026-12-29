#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/.." && pwd)"
if [[ -z "${ROM_PATH:-}" || ! -f "$ROM_PATH" ]]; then
    echo 'Definí ROM_PATH con tu archivo Adventure Island Classic (Europe).nes.' >&2
    exit 1
fi
ROM_PATH="$(realpath "$ROM_PATH")"
if [[ ! -f "$repo/android/app/jni/SDL/Android.mk" ]]; then
    echo 'Descargando SDL2 2.32.8...' >&2
    curl -L --fail https://github.com/libsdl-org/SDL/releases/download/release-2.32.8/SDL2-2.32.8.tar.gz | tar -xz -C "$repo/android"
    ln -s ../../SDL2-2.32.8 "$repo/android/app/jni/SDL"
fi
(cd "$repo" && python3 tools/translate.py "$ROM_PATH")
(cd "$repo/android" && ./gradlew assembleRelease)
cp "$repo/android/app/build/outputs/apk/release/app-release.apk" "$repo/AdventureIslandDeluxe-Android.apk"
echo "$repo/AdventureIslandDeluxe-Android.apk"
