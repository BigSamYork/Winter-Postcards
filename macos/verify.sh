#!/bin/bash
set -euo pipefail
dist="$(cd "${1:?usage: verify.sh ARCHIVE_DIRECTORY}" && pwd)"
stage="$(mktemp -d "${TMPDIR:-/tmp}/wp-mac-verify.XXXXXXXX")"
trap '/usr/bin/find "$stage" -depth -delete' EXIT
(cd "$dist" && shasum -a 256 -c SHA256SUMS)
xcrun clang++ -std=c++17 -DWINTER_JOURNEY -mmacosx-version-min=13.0 "$(dirname "$0")/../Code/WinterJourney/check_route.cpp" -o "$stage/clock"
"$stage/clock"
for kind in player screensaver; do
    ditto -x -k "$dist/WinterPostcards-macOS-universal-$kind.zip" "$stage"
done
app="$stage/Winter Postcards.app"
saver="$stage/Winter Postcards.saver"
for bundle in "$app" "$saver"; do
    /usr/bin/codesign --verify --strict --all-architectures "$bundle"
    plist="$bundle/Contents/Info.plist"
    exe="$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$plist")"
    [[ "$(/usr/libexec/PlistBuddy -c 'Print LSMinimumSystemVersion' "$plist")" == 13.0 ]]
    /usr/bin/lipo "$bundle/Contents/MacOS/$exe" -verify_arch x86_64 arm64
    [[ -s "$bundle/Contents/Resources/distribution-notices.txt" ]]
done
chmod u+x "$dist/WPVerify"
"$dist/WPVerify" "$app" "$saver" "$dist/render-$(uname -m).png"
"$app/Contents/MacOS/WinterPostcards" --check-window
