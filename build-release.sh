#!/bin/zsh
set -euo pipefail

ROOT="${0:A:h}"
cd "$ROOT"

xcodebuild \
  -project AlienFxTest.xcodeproj \
  -scheme AlienFxTest \
  -configuration Release \
  -derivedDataPath "$ROOT/build" \
  CODE_SIGN_IDENTITY=- CODE_SIGN_STYLE=Manual DEVELOPMENT_TEAM= \
  build

APP="$ROOT/build/Build/Products/Release/AlienFX.app"
if [[ -n "${ALIENFX_SIGNING_IDENTITY:-}" ]]; then
  codesign --force --sign "$ALIENFX_SIGNING_IDENTITY" --timestamp=none \
    --entitlements "$ROOT/AlienFxTest/AlienFxTest.entitlements" "$APP"
  codesign --verify --deep --strict "$APP"
fi
echo
echo "Build complete:"
echo "$APP"
echo
echo "Move AlienFX.app to /Applications before enabling Launch at Login."
