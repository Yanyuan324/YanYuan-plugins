#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
bundle="${1:-com.mcdonalds.gma.cn}"
version="${2:-7.0.480}"
build="${3:-202612152023}"
[[ "$bundle" =~ ^[A-Za-z0-9.-]+$ ]] || { echo "Invalid target bundle ID" >&2; exit 1; }
[[ "$version" =~ ^[0-9]+(\.[0-9]+){1,3}$ ]] || { echo "Invalid target version" >&2; exit 1; }
[[ "$build" =~ ^[0-9]+(\.[0-9]+){0,3}$ ]] || { echo "Invalid target build" >&2; exit 1; }
xcrun --sdk iphoneos --show-sdk-path >/dev/null
mkdir -p dist
xcrun --sdk iphoneos clang -target arm64-apple-ios15.0 -isysroot "$(xcrun --sdk iphoneos --show-sdk-path)" \
  -fobjc-arc -fblocks -O2 -Wall -Wextra -dynamiclib \
  "-DMCD_TARGET_BUNDLE_ID=\"$bundle\"" "-DMCD_TARGET_VERSION=\"$version\"" "-DMCD_TARGET_BUILD=\"$build\"" \
  -framework UIKit -framework Foundation -framework CoreGraphics \
  -Wl,-install_name,@rpath/MCDUILab.dylib \
  MCDUILab.m -o dist/MCDUILab.dylib
# Ad-hoc signature only; the user's signing tool must sign it again with the app.
codesign --force --sign - --timestamp=none dist/MCDUILab.dylib
file dist/MCDUILab.dylib
xcrun lipo -archs dist/MCDUILab.dylib
xcrun otool -L dist/MCDUILab.dylib
codesign --verify --strict dist/MCDUILab.dylib
shasum -a 256 dist/MCDUILab.dylib > dist/SHA256.txt
