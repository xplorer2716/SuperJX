#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Puts the plugin, the program, the licence and the user manual of one build in one archive (RQ-CIN-010, DEC-CIN-011, DEC-CIN-016).
# Adapted from the Xplorer editor, same owner and licence: .github/actions/package-deployment/ of XplorerEditor, commit 3345327.
#
# Reads: ARTEFACTS, folder with VST3 and Standalone; VERSION; SYSTEM; ARCHITECTURE; CONFIGURATION; MANUAL, the PDF; APPIMAGETOOL, on Linux.
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../../.." && pwd)"
temp="${RUNNER_TEMP:-$(mktemp -d)}"
# On Windows, D:/a is understood by Bash and by the actions that read the output; neither D:\a nor /d/a is by both
if command -v cygpath >/dev/null; then temp="$(cygpath -m "$temp")"; fi
content="$temp/deployment"
name="SuperJX-$VERSION-$SYSTEM-$ARCHITECTURE-$CONFIGURATION.zip"
archive="$temp/$name"

# RQ-CIN-010: an archive without one of its parts must not be published
require() {
    if [ ! -e "$1" ]; then
        echo "::error::missing part of the archive: $1"
        exit 1
    fi
}

# RQ-CIN-010, DEC-CIN-016: one file that starts without installing libraries. The tool is itself an AppImage, and the computers
# of GitHub cannot mount one
make_appimage() { # <program> <AppImage>
    local folder="$temp/SuperJX.AppDir"
    rm -rf "$folder"
    mkdir -p "$folder/usr/bin"
    cp "$1" "$folder/usr/bin/SuperJX"
    chmod +x "$folder/usr/bin/SuperJX"
    cp "$here/superjx.desktop" "$folder/"
    cp "$root/src/plugin/icon/superjx.png" "$folder/superjx.png"
    ln -s superjx.png "$folder/.DirIcon"
    ln -s usr/bin/SuperJX "$folder/AppRun"
    ARCH=x86_64 "$APPIMAGETOOL" --appimage-extract-and-run "$folder" "$2"
}

plugin="$ARTEFACTS/VST3/SuperJX.vst3"
case "$SYSTEM" in
    windows) program="$ARTEFACTS/Standalone/SuperJX.exe" ;;
    macos) program="$ARTEFACTS/Standalone/SuperJX.app" ;;
    linux) program="$ARTEFACTS/Standalone/SuperJX" ;;
    *)
        echo "::error::unknown system: $SYSTEM"
        exit 1
        ;;
esac
require "$plugin"
require "$program"
require "$MANUAL"

# Copied by name: the folder of a build also holds libraries and debugging files
rm -rf "$content" "$archive"
mkdir -p "$content"
cp "$root/LICENSE" "$content/"
cp "$MANUAL" "$content/SuperJX-User-Manual.pdf"
case "$SYSTEM" in
    macos)
        # The tool of macOS, which keeps the bundles as they were built; without the attributes, which would add a folder
        ditto "$plugin" "$content/SuperJX.vst3"
        ditto "$program" "$content/SuperJX.app"
        ditto -c -k --norsrc --noextattr "$content" "$archive"
        ;;
    *)
        cp -R "$plugin" "$content/"
        if [ "$SYSTEM" = linux ]; then
            make_appimage "$program" "$content/SuperJX-$VERSION-x86_64.AppImage"
        else
            cp "$program" "$content/"
        fi
        # CMake is on every computer that builds; zip is not on Windows
        (cd "$content" && cmake -E tar cf "$archive" --format=zip -- *)
        ;;
esac
require "$archive"

{
    echo "archive=$archive"
    echo "name=$name"
} >>"${GITHUB_OUTPUT:-/dev/stdout}"
