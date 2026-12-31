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
ad_test="$(mktemp -t mcd-ad-policy)"
trap 'rm -f "$ad_test"' EXIT
cc -std=c11 -Wall -Wextra -Werror test_ad_policy.c -o "$ad_test"
"$ad_test"
cc -std=c11 -Wall -Wextra -Werror test_badge_net_policy.c -o "$ad_test"
"$ad_test"
cc -std=c11 -Wall -Wextra -Werror test_policy.c -lm -o "$ad_test"
"$ad_test"
python3 -B test_endpoint_guard.py
python3 -B test_compact_touch.py MCDSwiftNativeTabs.swift
python3 -B test_menu_banner.py
python3 -B test_cold_start_handoff.py
python3 -B test_home_scroll_lock.py
python3 -B test_badge_return_policy.py
python3 -B test_native_badge_v66_policy.py
python3 -B test_native_badge_texture_policy.py
python3 -B test_native_badge_catalog_policy.py
python3 -B test_badge_session_v71.py
cc -std=c11 -Wall -Wextra -Werror test_badge_geometry.c -o "$ad_test"
"$ad_test"
# Run the shared primitive-range policy against actual SceneKit elements
# on the macOS runner before compiling the iOS target.
xcrun --sdk macosx clang -fobjc-arc -Wall -Wextra -Wno-deprecated-declarations test_badge_geometry_macos.m -framework Foundation -framework SceneKit -o "$ad_test"
"$ad_test"
cc -std=c11 -Wall -Wextra -Werror test_badge_material.c -o "$ad_test"
"$ad_test"
xcrun --sdk macosx clang -fobjc-arc -Wall -Wextra -Wno-deprecated-declarations test_badge_material_macos.m -framework Foundation -framework CoreGraphics -framework SceneKit -o "$ad_test"
"$ad_test"
sdk_version="$(xcrun --sdk iphoneos --show-sdk-version)"
echo "iOS SDK: $sdk_version"
[[ "${sdk_version%%.*}" -ge 26 ]] || { echo "iOS 26 SDK required for real Liquid Glass API"; exit 1; }
xcrun --sdk iphoneos --show-sdk-path >/dev/null
mkdir -p dist
sdk_path="$(xcrun --sdk iphoneos --show-sdk-path)"
xcrun --sdk iphoneos clang -target arm64-apple-ios15.0 -isysroot "$sdk_path" \
  -fobjc-arc -fblocks -O2 -Wall -Wextra -c \
  "-DMCD_TARGET_BUNDLE_ID=\"$bundle\"" "-DMCD_TARGET_VERSION=\"$version\"" "-DMCD_TARGET_BUILD=\"$build\"" \
  MCDUILab.m -o dist/MCDUILab.o
# Link through swiftc so the Swift runtime/autolink entries are resolved.
# No third-party dependencies; the only Swift code is the SwiftUI TabView bridge.
xcrun --sdk iphoneos swiftc -target arm64-apple-ios15.0 -sdk "$sdk_path" \
  -swift-version 5 -parse-as-library -O -emit-library -module-name MCDUILabSwift \
  MCDSwiftNativeTabs.swift dist/MCDUILab.o \
  -framework UIKit -framework Foundation -framework CoreGraphics -framework SwiftUI -framework UniformTypeIdentifiers -framework SceneKit \
  -Xlinker -install_name -Xlinker @rpath/MCDUILab.dylib \
  -o dist/MCDUILab.dylib
rm -f dist/MCDUILab.o
# Ad-hoc signature only; the user's signing tool must sign it again with the app.
codesign --force --sign - --timestamp=none dist/MCDUILab.dylib
file dist/MCDUILab.dylib
xcrun lipo -archs dist/MCDUILab.dylib
xcrun otool -L dist/MCDUILab.dylib
codesign --verify --strict dist/MCDUILab.dylib
shasum -a 256 dist/MCDUILab.dylib > dist/SHA256.txt
