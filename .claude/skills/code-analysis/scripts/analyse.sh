#!/usr/bin/env bash
# Static analysis of the code of SuperJX with Cppcheck (RQ-BLD-007, TASK-BLD-005).
set -euo pipefail

root="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"

usage() {
    cat >&2 <<'TEXT'
usage: analyse.sh [all] [<file or folder>...]
       Critical (error) and major (warning) findings of Cppcheck; exit code 1 if there is one.
       all: shows the other severities too, which never fail.
       Without a file: src, tools and tests.
TEXT
    exit 2
}

[[ "${1:-}" == -* ]] && usage
shown='^(error|warning)\|'
if [[ "${1:-}" == all ]]; then
    shown='^(error|warning|performance|portability|style)\|'
    shift
fi
if ! command -v cppcheck >/dev/null; then
    echo "analyse.sh: Cppcheck is missing. Install it: apt-get install cppcheck, brew install cppcheck or winget install Cppcheck.Cppcheck" >&2
    exit 2
fi

cd "$root"
targets=("$@")
[[ $# -gt 0 ]] || targets=(src tools tests)
includes=(-I src -I tools -I tests)
tokens="$(find build -path '*/src/design/generated' -type d -print -quit 2>/dev/null || true)"
if [[ -z "$tokens" ]]; then
    echo "analyse.sh: the generated headers are missing. Run: cmake --preset core && cmake --build --preset core" >&2
    exit 2
fi
includes+=(-I "$tokens")

findings="$(mktemp)"
trap 'rm -f "$findings"' EXIT
# Without the headers of JUCE and Catch2: with them, Cppcheck stops at their macros and skips the rest of the file.
# Libraries of another test framework do not help. unusedFunction does not see the calls of the tests nor of JUCE.
analysed="$(cppcheck -j "$(nproc 2>/dev/null || echo 2)" --std=c++20 --language=c++ --enable=all --inconclusive \
    --check-level=exhaustive --inline-suppr --suppress=missingInclude --suppress=missingIncludeSystem \
    --suppress=unusedFunction --suppress=unmatchedSuppression --suppress=checkersReport \
    --template='{severity}|{id}|{file}:{line}|{message}' "${includes[@]}" "${targets[@]}" 2>"$findings" \
    | sed -nE 's/^Checking ([^:]+\.cpp).*\.\.\.$/\1/p' | sort -u | wc -l)"

grep -E "$shown" "$findings" | sort | tr '|' ' ' || true
critical="$(grep -c '^error|' "$findings" || true)"
major="$(grep -c '^warning|' "$findings" || true)"
minor="$(grep -cE '^(performance|portability|style)\|' "$findings" || true)"
echo "$analysed files analysed: $critical critical, $major major, $minor minor"
[[ "$analysed" -gt 0 && "$critical" -eq 0 && "$major" -eq 0 ]]
