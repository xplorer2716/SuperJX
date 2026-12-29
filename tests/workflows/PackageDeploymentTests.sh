#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Content of the delivery archives of the three systems, made from false programs (RQ-CIN-010, DEC-CIN-011, DEC-CIN-016).
# Usage: PackageDeploymentTests.sh <path of package-deployment.sh>
set -uo pipefail

script="$1"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
failures=0
version='2026.12.28-1740'

# RQ-CIN-010: compares a result with the expected one
check() { # <label> <expected> <actual>
    if [ "$2" = "$3" ]; then
        echo "ok    $1"
    else
        echo "FAIL  $1: expected '$2', got '$3'"
        failures=$((failures + 1))
    fi
}

# RQ-CIN-010: what a build leaves, useless files included
build_for() { # <system> <folder>
    mkdir -p "$2/Standalone" "$2/VST3/SuperJX.vst3/Contents"
    echo plugin >"$2/VST3/SuperJX.vst3/Contents/plugin"
    echo useless | tee "$2/VST3/SuperJX.lib" "$2/Standalone/SuperJX.pdb" "$2/SuperJX_SharedCode.lib" >/dev/null
    case "$1" in
        windows) echo program >"$2/Standalone/SuperJX.exe" ;;
        macos) mkdir -p "$2/Standalone/SuperJX.app/Contents/MacOS" && echo program >"$2/Standalone/SuperJX.app/Contents/MacOS/SuperJX" ;;
        linux) echo program >"$2/Standalone/SuperJX" ;;
    esac
}

# DEC-CIN-016: false tools. The one of the AppImage writes the list of what it received; that of macOS only exists there
mkdir "$work/tools"
cat >"$work/tools/appimagetool" <<'TOOL'
#!/usr/bin/env bash
(cd "$2" && find . ! -type d | LC_ALL=C sort) >"$3"
TOOL
if ! command -v ditto >/dev/null; then
    cat >"$work/tools/ditto" <<'TOOL'
#!/usr/bin/env bash
if [ "$1" = -c ]; then cd "${@: -2:1}" && cmake -E tar cf "${@: -1}" --format=zip -- *; else cp -R "$1" "$2"; fi
TOOL
fi
chmod +x "$work/tools/"*
export PATH="$work/tools:$PATH"

# RQ-CIN-010: runs the script; gives its exit code, and its outputs in a file
package() { # <system> <architecture> <configuration> <folder of the build> [manual]
    : >"$work/outputs"
    rm -rf "$work/temp" && mkdir "$work/temp"
    MANUAL="${5-$work/manual.pdf}" ARTEFACTS="$4" VERSION="$version" SYSTEM="$1" ARCHITECTURE="$2" CONFIGURATION="$3" APPIMAGETOOL="$work/tools/appimagetool" \
        RUNNER_TEMP="$work/temp" GITHUB_OUTPUT="$work/outputs" bash "$script" >"$work/log" 2>&1
}

# RQ-CIN-010: an output of the script
output() { sed -n "s/^$1=//p" "$work/outputs"; }

# RQ-CIN-010: opens the archive in an empty folder, with CMake: the Windows computers of GitHub do not have unzip
open_archive() {
    rm -rf "$work/opened" && mkdir "$work/opened"
    (cd "$work/opened" && cmake -E tar xf "$(output archive)")
}

# RQ-CIN-010: names at the top of the opened archive, hidden ones included, on one line
top_of_archive() { (cd "$work/opened" && find . -mindepth 1 -maxdepth 1 | cut -c3- | LC_ALL=C sort | paste -sd ' ' -); }

echo manual >"$work/manual.pdf"

while read -r system architecture program; do
    echo "GIVEN a build for $system"
    build_for "$system" "$work/$system"
    package "$system" "$architecture" release "$work/$system"
    check "THEN the archive is made" 0 "$?"
    name="SuperJX-$version-$system-$architecture-release.zip"
    check "THEN its name tells the version, the system, the architecture and the configuration" "$name" "$(output name)"
    check "THEN its file has this name" "$name" "$(basename "$(output archive)")"
    # On Windows, the next actions do not know the paths of Bash, such as /d/a
    if command -v cygpath >/dev/null; then
        check "THEN every program understands its path" "$(cygpath -m "$(output archive)")" "$(output archive)"
    fi
    open_archive
    check "THEN it holds the plugin, the program, the licence and the manual only" \
        "$(printf '%s\n' LICENSE SuperJX-User-Manual.pdf SuperJX.vst3 "$program" | LC_ALL=C sort | paste -sd ' ' -)" "$(top_of_archive)"
    check "THEN the manual is whole" manual "$(cat "$work/opened/SuperJX-User-Manual.pdf")"
    check "THEN the plugin is whole" plugin "$(cat "$work/opened/SuperJX.vst3/Contents/plugin")"
    if [ "$system" = linux ]; then
        check "THEN the AppImage has the program, its icon and its description" \
            './.DirIcon ./AppRun ./superjx.desktop ./superjx.png ./usr/bin/SuperJX' \
            "$(paste -sd ' ' "$work/opened/$program")"
    fi

    for part in "Standalone/${program/-$version-x86_64.AppImage/}" VST3/SuperJX.vst3; do
        echo "GIVEN a build for $system without $part"
        rm -rf "$work/part" && cp -R "$work/$system" "$work/part" && rm -rf "$work/part/${part:?}"
        package "$system" "$architecture" release "$work/part"
        check "THEN the archive is refused" 1 "$?"
        check "THEN the missing part is named" 1 "$(grep -c "::error::.*$part" "$work/log")"
        check "THEN there is no output" '' "$(output archive)"
    done
done <<LIST
windows x64 SuperJX.exe
macos arm64 SuperJX.app
linux x64 SuperJX-$version-x86_64.AppImage
LIST

echo "GIVEN a build without a manual"
package windows x64 release "$work/windows" "$work/none.pdf"
check "THEN the archive is refused" 1 "$?"
check "THEN the manual is named" 1 "$(grep -c '::error::.*none.pdf' "$work/log")"

echo "GIVEN an unknown system"
package plan9 x64 release "$work/windows"
check "THEN the archive is refused" 1 "$?"

echo "$failures failure(s)"
[ "$failures" -eq 0 ]
