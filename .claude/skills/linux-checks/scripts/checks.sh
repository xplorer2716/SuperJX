#!/usr/bin/env bash
# Checks of SuperJX on Linux, without the owner's computer (TASK-BLD-004, TASK-DOC-001; RQ-BLD-002, RQ-BLD-003, RQ-DSN-001).
set -euo pipefail

root="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
sources="$root/build/plugin/_deps"
program="$root/build/plugin/src/plugin/SuperJX_artefacts/Release/Standalone/SuperJX"

usage() {
    cat >&2 <<'TEXT'
usage: checks.sh tests                      build both presets, then run all their tests
       checks.sh clean <folder>             build and test `core` from the staged files; the folder is new or made by this command
       checks.sh window <image.png>         capture the window of the standalone program at 100 %
       checks.sh picture                    make the picture of the README again: the same window, with an example sound
       checks.sh mockup <image.png>         build the mockup again and draw it at 200 %
       checks.sh align <window.png>         build the mockup again and compare the places of its controls with a capture
       checks.sh beside <out> <image>...    put images one below the other
TEXT
    exit 2
}

# RQ-BLD-003: the whole suites; a virtual screen, since some tests of the interface fail without any.
run_tests() {
    cd "$root"
    cmake --build --preset core -j4
    cmake --build --preset plugin -j4
    ctest --preset core -j4
    xvfb-run -a ctest --preset plugin -j4
}

# RQ-BLD-001: only the staged files, with the sources already downloaded.
test_clean_copy() {
    local folder="$1" mark="$1/.superjx-clean-copy"
    if [[ -e "$folder" && ! -e "$mark" && -n "$(ls -A "$folder")" ]]; then
        echo "checks.sh: $folder is not empty and was not made by this command" >&2
        exit 1
    fi
    mkdir -p "$folder"
    folder="$(cd "$folder" && pwd)"
    touch "$folder/.superjx-clean-copy"
    # A file taken out of Git must not stay from an earlier copy; the build folder is kept, to be faster
    find "$folder" -mindepth 1 -maxdepth 1 ! -name build ! -name .superjx-clean-copy -exec rm -rf {} +
    git -C "$root" checkout-index -a -f --prefix="$folder/"
    cd "$folder"
    cmake --preset core -DFETCHCONTENT_SOURCE_DIR_JUCE="$sources/juce-src" \
        -DFETCHCONTENT_SOURCE_DIR_CATCH2="$sources/catch2-src"
    cmake --build --preset core -j4
    ctest --preset core -j4
}

# RQ-BLD-002: the real program, with settings of its own so that the user's are not touched. The second argument is a command
# that uses the window before the capture; it gets the process id of the program.
capture_window() {
    local home
    home="$(mktemp -d)"
    HOME="$home" XDG_CONFIG_HOME="$home/.config" PROGRAM="$program" IMAGE="$1" PREPARE="${2:-true}" \
        xvfb-run -a -s "-screen 0 3000x1900x24" bash -c \
        '"$PROGRAM" & shown=$!; sleep 6; "$PREPARE" "$shown"; import -window root "$IMAGE"; kill "$shown"; wait "$shown" || true'
    rm -rf "$home"
    convert "$1" -trim +repage "$1"
}

# RQ-DOC-002: a capture of the program, never of the mockup.
make_readme_picture() {
    local capture
    capture="$(mktemp --suffix=.png)"
    capture_window "$capture" "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/set_example_sound.sh"
    convert "$capture" -quality 92 "$root/docs/images/superjx-window.jpg"
    rm "$capture"
}

# RQ-DSN-001: the mockup reads the tokens, so it follows them.
draw_mockup() {
    python3 "$root/docs/mockup/build_window_mockup.py"
    MOCKUP="$root/docs/mockup/superjx-window-v2.svg" IMAGE="$1" SCALE="${2:-2}" node -e '
        (async () => {
            const browser = await require("playwright").chromium.launch();
            const page = await browser.newPage({viewport: {width: 1440, height: 848}, deviceScaleFactor: Number(process.env.SCALE)});
            await page.goto("file://" + process.env.MOCKUP);
            await page.screenshot({path: process.env.IMAGE});
            await browser.close();
        })();'
}

# RQ-DSN-009: the mockup follows the window (section 7.4 of FTR-DSN-001).
compare_places() {
    local folder
    folder="$(mktemp -d)"
    trap "rm -rf '$folder'" EXIT
    draw_mockup "$folder/mockup.png" 1
    python3 "$(dirname "${BASH_SOURCE[0]}")/compare_edges.py" "$folder/mockup.png" "$1"
}

command="${1:-}"
[[ $# -gt 0 ]] && shift
case "$command:$#" in
    tests:0) run_tests ;;
    clean:1) test_clean_copy "$1" ;;
    window:1) capture_window "$1" ;;
    picture:0) make_readme_picture ;;
    mockup:1) draw_mockup "$1" ;;
    align:1) compare_places "$1" ;;
    beside:[2-9]) convert "${@:2}" -background black -append "$1" ;;
    *) usage ;;
esac
