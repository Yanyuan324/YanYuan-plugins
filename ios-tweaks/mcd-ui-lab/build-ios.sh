#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
bundle="${1:-com.mcdonalds.gma.cn}"
version="${2:-7.0.480}"
build="${3:-202612152023}"
[[ "$bundle" =~ ^[A-Za-z0-9.-]+$ ]] || { echo "Invalid target bundle ID" >&2; exit 1; }
[[ "$version" =~ ^[0-9]+(\.[0-9]+){1,3}$ ]] || { echo "Invalid target version" >&2; exit 1; }
[[ "$build" =~ ^[0-9]+(\.[0-9]+){0,3}$ ]] || { echo "Invalid target build" >&2; exit 1; }
# The free macOS 15 runners default to Xcode 16.4. Select an installed
# Xcode 26 SDK so the public UIGlassEffect API is actually in this binary.
for xcode in /Applications/Xcode_26.3.app /Applications/Xcode_26.2.app /Applications/Xcode_26.1.1.app /Applications/Xcode_26.0.1.app /Applications/Xcode_26.app; do
  if [[ -d "$xcode/Contents/Developer" ]]; then export DEVELOPER_DIR="$xcode/Contents/Developer"; break; fi
done
# Prevent the known UITableView row-estimation recursion from returning.
python3 - <<'PY'
from pathlib import Path
src=Path("MCDUILab.m").read_text()
block=src.split("@implementation MCDLab14MyDelegate",1)[1].split("static MCDLab14MyDelegate *MCDMyDelegate",1)[0]
for signature in (
    "- (BOOL)validForCallbacks:",
    "- (CGFloat)tableView:(UITableView *)table heightForRowAtIndexPath:",
    "- (CGFloat)tableView:(UITableView *)table estimatedHeightForRowAtIndexPath:",
    "- (NSIndexPath *)tableView:(UITableView *)table willSelectRowAtIndexPath:",
):
    body=block.split(signature,1)[1].split("\n}",1)[0]
    assert not any(name in body for name in ("MCDTableSignature","numberOfRows","numberOfSections","visibleCells","beginUpdates","endUpdates")), signature
print("Row callback recursion guard passed")
PY
sdk_version="$(xcrun --sdk iphoneos --show-sdk-version)"
echo "iOS SDK: $sdk_version"
[[ "${sdk_version%%.*}" -ge 26 ]] || { echo "iOS 26 SDK required for real Liquid Glass API"; exit 1; }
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
