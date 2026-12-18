#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION="${1:-1.1.0}"
BUILD_DIR="${2:-$ROOT/build}"
OUT_DIR="${3:-$ROOT/dist/macos}"
mkdir -p "$OUT_DIR"
WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/deherz-package.XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT

VST3="$BUILD_DIR/DEHERZ_artefacts/Release/VST3/DEHERZ.vst3"
AU="$BUILD_DIR/DEHERZ_artefacts/Release/AU/DEHERZ.component"
[[ -d "$VST3" ]] || { echo "Missing VST3 bundle: $VST3" >&2; exit 1; }
[[ -d "$AU" ]] || { echo "Missing AU bundle: $AU" >&2; exit 1; }

mkdir -p "$WORK_DIR/stage-vst3/DEHERZ.vst3" "$WORK_DIR/stage-au/DEHERZ.component" \
  "$WORK_DIR/stage-docs/Library/Application Support/DEHERZ/Docs/licenses"
ditto "$VST3" "$WORK_DIR/stage-vst3/DEHERZ.vst3"
ditto "$AU" "$WORK_DIR/stage-au/DEHERZ.component"
cp "$ROOT/docs/QuickStart.txt" "$ROOT/docs/ThirdPartyNotices.txt" "$ROOT/docs/JUCE.spdx.json" \
  "$ROOT/LICENSE" "$WORK_DIR/stage-docs/Library/Application Support/DEHERZ/Docs/"
cp "$ROOT/Assets/OFL.txt" "$WORK_DIR/stage-docs/Library/Application Support/DEHERZ/Docs/"
cp "$ROOT/docs/licenses/"* "$WORK_DIR/stage-docs/Library/Application Support/DEHERZ/Docs/licenses/"

pkgbuild --root "$WORK_DIR/stage-vst3" \
  --identifier audio.fork.deherz.vst3 --version "$VERSION" \
  --install-location "/Library/Audio/Plug-Ins/VST3" "$WORK_DIR/DEHERZ-VST3.pkg"
pkgbuild --root "$WORK_DIR/stage-au" \
  --identifier audio.fork.deherz.au --version "$VERSION" \
  --install-location "/Library/Audio/Plug-Ins/Components" "$WORK_DIR/DEHERZ-AU.pkg"
pkgbuild --root "$WORK_DIR/stage-docs" \
  --identifier audio.fork.deherz.docs --version "$VERSION" \
  --install-location "/" "$WORK_DIR/DEHERZ-Docs.pkg"

sed "s/@VERSION@/$VERSION/g" "$ROOT/packaging/macos/Distribution.xml.in" > "$WORK_DIR/Distribution.xml"
productbuild --distribution "$WORK_DIR/Distribution.xml" \
  --package-path "$WORK_DIR" \
  "$OUT_DIR/DEHERZ-$VERSION-macOS-Installer.pkg"

DMG_ROOT="$WORK_DIR/DEHERZ-$VERSION-macOS"
mkdir -p "$DMG_ROOT"
ditto "$VST3" "$DMG_ROOT/DEHERZ.vst3"
ditto "$AU" "$DMG_ROOT/DEHERZ.component"
cp "$ROOT/packaging/macos/Install.command" "$DMG_ROOT/Install DEHERZ.command"
cp "$ROOT/docs/QuickStart.txt" "$ROOT/docs/ThirdPartyNotices.txt" "$ROOT/docs/JUCE.spdx.json" "$DMG_ROOT/"
cp "$ROOT/LICENSE" "$DMG_ROOT/LICENSE-AGPLv3.txt"
cp "$ROOT/Assets/OFL.txt" "$DMG_ROOT/"
mkdir -p "$DMG_ROOT/licenses"
cp "$ROOT/docs/licenses/"* "$DMG_ROOT/licenses/"
chmod +x "$DMG_ROOT/Install DEHERZ.command"
ditto -c -k --sequesterRsrc --keepParent "$DMG_ROOT" "$OUT_DIR/DEHERZ-$VERSION-macOS-Manual.zip"
hdiutil create -volname "DEHERZ $VERSION" -srcfolder "$DMG_ROOT" -ov -format UDZO \
  "$OUT_DIR/DEHERZ-$VERSION-macOS-Installer.dmg"
