#!/bin/bash
# Build a distributable Universal Binary .pkg for Track Memo.
#
# Optional environment variables (needed for a signed/notarized release):
#   CMAKE                       path to cmake (default: cmake in PATH,
#                               falling back to the /tmp download)
#   DEVELOPER_ID_APPLICATION    "Developer ID Application: Name (TEAMID)"
#   DEVELOPER_ID_INSTALLER      "Developer ID Installer: Name (TEAMID)"
#   NOTARY_PROFILE              notarytool keychain profile name
#
# Without the signing variables this produces an unsigned .pkg, which
# Gatekeeper will block on other people's Macs (useful only for testing).
set -euo pipefail
cd "$(dirname "$0")/.."

CMAKE="${CMAKE:-$(command -v cmake || echo /tmp/cmake-3.31.6-macos-universal/CMake.app/Contents/bin/cmake)}"
VERSION="0.1.0"
BUILD_DIR="build-release"
DIST_DIR="dist"
COMPONENT="Track Memo.component"

"$CMAKE" -B "$BUILD_DIR" -G "Unix Makefiles" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
"$CMAKE" --build "$BUILD_DIR" -j8 --target TrackMemo_AU

BUILT="$BUILD_DIR/TrackMemo_artefacts/Release/AU/$COMPONENT"
echo "Built: $BUILT"
lipo -info "$BUILT/Contents/MacOS/Track Memo"

mkdir -p "$DIST_DIR/pkgroot"
rm -rf "$DIST_DIR/pkgroot/$COMPONENT"
cp -R "$BUILT" "$DIST_DIR/pkgroot/"

if [ -n "${DEVELOPER_ID_APPLICATION:-}" ]; then
    codesign --force --options runtime --timestamp \
        --sign "$DEVELOPER_ID_APPLICATION" \
        "$DIST_DIR/pkgroot/$COMPONENT"
    codesign --verify --deep --strict "$DIST_DIR/pkgroot/$COMPONENT"
else
    echo "WARNING: DEVELOPER_ID_APPLICATION not set; component stays ad-hoc signed."
fi

PKG="$DIST_DIR/TrackMemo-$VERSION.pkg"
PKGBUILD_ARGS=(
    --root "$DIST_DIR/pkgroot"
    --identifier "jp.yarimizu.trackmemo"
    --version "$VERSION"
    --install-location "/Library/Audio/Plug-Ins/Components"
)
if [ -n "${DEVELOPER_ID_INSTALLER:-}" ]; then
    PKGBUILD_ARGS+=(--sign "$DEVELOPER_ID_INSTALLER")
else
    echo "WARNING: DEVELOPER_ID_INSTALLER not set; pkg is unsigned."
fi
pkgbuild "${PKGBUILD_ARGS[@]}" "$PKG"
echo "Packaged: $PKG"

if [ -n "${NOTARY_PROFILE:-}" ]; then
    xcrun notarytool submit "$PKG" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$PKG"
    echo "Notarized and stapled: $PKG"
else
    echo "Skipping notarization (NOTARY_PROFILE not set)."
fi
