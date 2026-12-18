#!/usr/bin/env bash
set -euo pipefail

ARCHIVE_LINE="$(awk '/^__DEHERZ_PAYLOAD__$/ { print NR + 1; exit }' "$0")"
if [[ -z "$ARCHIVE_LINE" ]]; then
  echo "Installer payload is missing." >&2
  exit 1
fi

TEMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TEMP_DIR"' EXIT
tail -n +"$ARCHIVE_LINE" "$0" | tar -xz -C "$TEMP_DIR"

ask_yes_no() {
  local prompt="$1"
  local answer
  read -r -p "$prompt [Y/n] " answer
  [[ -z "$answer" || "$answer" =~ ^[Yy]$ ]]
}

install_bundle() {
  local format="$1"
  local default_dir="$2"
  local source="$TEMP_DIR/$3"
  local target_dir
  read -r -p "$format install folder [$default_dir]: " target_dir
  target_dir="${target_dir:-$default_dir}"
  mkdir -p "$target_dir"
  cp -a "$source" "$target_dir/"
  printf 'Installed %s in %s\n' "$format" "$target_dir"
}

installed_any=false
if ask_yes_no "Install VST3?"; then
  install_bundle "VST3" "$HOME/.vst3" "DEHERZ.vst3"
  installed_any=true
fi
if ask_yes_no "Install LV2?"; then
  install_bundle "LV2" "$HOME/.lv2" "DEHERZ.lv2"
  installed_any=true
fi
if [[ "$installed_any" != true ]]; then
  echo "No plug-in format selected. Nothing was installed."
  exit 1
fi

DOC_DIR="$HOME/.local/share/doc/deherz"
mkdir -p "$DOC_DIR"
cp "$TEMP_DIR/QuickStart.txt" "$TEMP_DIR/ThirdPartyNotices.txt" "$DOC_DIR/"
cp "$TEMP_DIR/JUCE.spdx.json" "$TEMP_DIR/LICENSE-AGPLv3.txt" "$DOC_DIR/"
cp "$TEMP_DIR/OFL.txt" "$DOC_DIR/"
cp -a "$TEMP_DIR/licenses" "$DOC_DIR/"
printf 'Documentation installed in %s\n' "$DOC_DIR"
