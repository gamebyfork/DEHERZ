#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION="${1:-1.1.0}"
BUILD_DIR="${2:-$ROOT/build}"
OUT_DIR="${3:-$ROOT/dist/linux}"
VST3="$BUILD_DIR/DEHERZ_artefacts/Release/VST3/DEHERZ.vst3"
LV2="$BUILD_DIR/DEHERZ_artefacts/Release/LV2/DEHERZ.lv2"

[[ -d "$VST3" ]] || { echo "Missing VST3 bundle: $VST3" >&2; exit 1; }
[[ -d "$LV2" ]] || { echo "Missing LV2 bundle: $LV2" >&2; exit 1; }
command -v dpkg-deb >/dev/null || { echo "dpkg-deb is required." >&2; exit 1; }
command -v rpmbuild >/dev/null || { echo "rpmbuild is required." >&2; exit 1; }

mkdir -p "$OUT_DIR"
WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/deherz-linux-package.XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT

copy_docs() {
  local destination="$1"
  mkdir -p "$destination"
  cp "$ROOT/docs/QuickStart.txt" "$ROOT/docs/ThirdPartyNotices.txt" "$ROOT/docs/JUCE.spdx.json" "$destination/"
  cp "$ROOT/LICENSE" "$destination/LICENSE-AGPLv3.txt"
  cp "$ROOT/Assets/OFL.txt" "$destination/"
  cp -a "$ROOT/docs/licenses" "$destination/"
}

build_format_packages() {
  local format="$1"
  local bundle="$2"
  local plugin_dir="$3"
  local package="deherz-$format"
  local stage="$WORK_DIR/$package/root"
  local docs="$stage/usr/share/doc/$package"
  local top="$WORK_DIR/$package/rpmbuild"
  local files="$top/BUILD/$package.files"

  mkdir -p "$stage/$plugin_dir" "$stage/DEBIAN" "$docs" "$top/BUILD" "$top/BUILDROOT" \
    "$top/RPMS" "$top/SOURCES" "$top/SPECS" "$top/SRPMS"
  cp -a "$bundle" "$stage/$plugin_dir/"
  copy_docs "$docs"

  cat > "$stage/DEBIAN/control" <<CONTROL
Package: $package
Version: $VERSION
Section: sound
Priority: optional
Architecture: amd64
Maintainer: fork
Description: DEHERZ $format plug-in
 Pitch-shift tuning correction to A = 440 Hz while preserving tempo.
CONTROL
  dpkg-deb --build --root-owner-group "$stage" \
    "$OUT_DIR/${package}_${VERSION}_amd64.deb"

  find "$stage/usr" -type f -print | sed "s#^$stage##" > "$files"
  cat > "$top/SPECS/$package.spec" <<SPEC
Name: $package
Version: $VERSION
Release: 1
Summary: DEHERZ $format plug-in
License: AGPL-3.0-only
BuildArch: x86_64
Packager: fork

%description
Pitch-shift tuning correction to A = 440 Hz while preserving tempo.

%install
mkdir -p %{buildroot}/usr
cp -a "$stage/usr"/. %{buildroot}/usr/

%files -f %{_builddir}/$package.files
SPEC
  rpmbuild --define "_topdir $top" -bb "$top/SPECS/$package.spec"
  cp "$top/RPMS/x86_64/$package-$VERSION-1.x86_64.rpm" \
    "$OUT_DIR/$package-$VERSION-1.x86_64.rpm"

  local manual="$WORK_DIR/$package/manual"
  mkdir -p "$manual"
  cp -a "$bundle" "$manual/"
  cp "$ROOT/docs/QuickStart.txt" "$ROOT/docs/ThirdPartyNotices.txt" "$ROOT/docs/JUCE.spdx.json" "$manual/"
  cp "$ROOT/LICENSE" "$manual/LICENSE-AGPLv3.txt"
  cp "$ROOT/Assets/OFL.txt" "$manual/"
  cp -a "$ROOT/docs/licenses" "$manual/"
  tar -czf "$OUT_DIR/DEHERZ-$VERSION-Linux-$format.tar.gz" -C "$manual" .
}

build_format_packages "vst3" "$VST3" "usr/lib/vst3"
build_format_packages "lv2" "$LV2" "usr/lib/lv2"

PAYLOAD="$WORK_DIR/installer-payload"
mkdir -p "$PAYLOAD"
cp -a "$VST3" "$LV2" "$PAYLOAD/"
cp "$ROOT/docs/QuickStart.txt" "$ROOT/docs/ThirdPartyNotices.txt" "$ROOT/docs/JUCE.spdx.json" \
  "$ROOT/Assets/OFL.txt" "$PAYLOAD/"
cp "$ROOT/LICENSE" "$PAYLOAD/LICENSE-AGPLv3.txt"
cp -a "$ROOT/docs/licenses" "$PAYLOAD/"
cat "$ROOT/packaging/linux/install.sh" > "$OUT_DIR/DEHERZ-$VERSION-Linux-Installer.run"
printf '\n__DEHERZ_PAYLOAD__\n' >> "$OUT_DIR/DEHERZ-$VERSION-Linux-Installer.run"
tar -czf - -C "$PAYLOAD" . >> "$OUT_DIR/DEHERZ-$VERSION-Linux-Installer.run"
chmod +x "$OUT_DIR/DEHERZ-$VERSION-Linux-Installer.run"
