#!/bin/bash
set -euo pipefail

SOURCE_DIR="$(cd "$(dirname "$0")" && pwd)"
DOC_DIR="$HOME/Library/Application Support/DEHERZ/Docs"

SELECTED=$(/usr/bin/osascript <<'APPLESCRIPT'
set formats to {"VST3", "Audio Unit"}
set selectedFormats to choose from list formats with prompt "Select plug-in formats to install" with title "DEHERZ Installer" with multiple selections allowed
if selectedFormats is false then error number -128
set AppleScript's text item delimiters to ","
return selectedFormats as text
APPLESCRIPT
)

choose_target() {
    local formatName="$1"
    local defaultPath="$2"
    mkdir -p "$defaultPath"
    /usr/bin/osascript - "$formatName" "$defaultPath" <<'APPLESCRIPT'
on run argv
    set formatName to item 1 of argv
    set defaultFolder to POSIX file (item 2 of argv) as alias
    set targetFolder to choose folder with prompt ("Choose the install folder for " & formatName) default location defaultFolder
    return POSIX path of targetFolder
end run
APPLESCRIPT
}

if [[ "$SELECTED" == *"VST3"* ]]; then
    target="$(choose_target "VST3" "$HOME/Library/Audio/Plug-Ins/VST3")"
    /usr/bin/ditto "$SOURCE_DIR/DEHERZ.vst3" "${target%/}/DEHERZ.vst3"
fi

if [[ "$SELECTED" == *"Audio Unit"* ]]; then
    target="$(choose_target "Audio Unit" "$HOME/Library/Audio/Plug-Ins/Components")"
    /usr/bin/ditto "$SOURCE_DIR/DEHERZ.component" "${target%/}/DEHERZ.component"
fi

mkdir -p "$DOC_DIR"
cp "$SOURCE_DIR/QuickStart.txt" "$SOURCE_DIR/ThirdPartyNotices.txt" \
    "$SOURCE_DIR/JUCE.spdx.json" "$DOC_DIR/"
cp "$SOURCE_DIR/LICENSE-AGPLv3.txt" "$SOURCE_DIR/OFL.txt" "$DOC_DIR/"
mkdir -p "$DOC_DIR/licenses"
cp "$SOURCE_DIR/licenses/"* "$DOC_DIR/licenses/"

/usr/bin/osascript -e 'display dialog "DEHERZ installation is complete. Rescan plug-ins in your DAW." buttons {"OK"} with title "DEHERZ Installer"'
