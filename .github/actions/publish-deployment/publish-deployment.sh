#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Adds an archive, and the user manual if it is given, to the GitHub release of the commit, which the first workflow to end makes
# (RQ-CIN-008, RQ-CIN-009, RQ-CIN-011, RQ-CIN-014, DEC-CIN-013, DEC-DOC-008).
# Adapted from the Xplorer editor, same owner and licence: .github/actions/publish-deployment/ of XplorerEditor, commit 3345327.
#
# Reads: ARCHIVE; DISPLAY_VERSION; FULL_VERSION, the tag; STAGE, empty for a release; MANUAL, the PDF
# or nothing; GITHUB_SHA; GH_TOKEN.
# shellcheck disable=SC2016 # The quotes of Markdown in the notes
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
notes="${RUNNER_TEMP:-$(mktemp -d)}/release-notes.md"

# RQ-CIN-011: version of the pre-release that a merge into main promotes, which is its second parent; empty without a merge
promoted_version() {
    local commit
    if commit="$(git rev-parse --verify --quiet 'HEAD^2')"; then
        TZ=UTC git log -1 --format=%cd --date=format-local:'%Y.%m.%d-%H%M-preprod' "$commit"
    fi
}

# RQ-CIN-011: a release follows a release, and a pre-release a pre-release. The names of the versions sort by date
previous_tag() { # <pattern>
    git tag --merged HEAD --list "$1" --sort=-refname | grep -vxF "$FULL_VERSION" | head -n 1 || true
}

# RQ-CIN-011
write_notes() {
    local previous promoted
    if [ -z "$STAGE" ]; then
        echo "Release \`$FULL_VERSION\` of SuperJX."
        promoted="$(promoted_version)"
        if [ -n "$promoted" ]; then
            printf '\nPromotes the pre-release `%s`.\n' "$promoted"
        fi
        previous="$(previous_tag '????.??.??-????')"
    else
        echo "**Pre-release \`$FULL_VERSION\`, built from \`dev\` to be tried: this is not a production release.**"
        previous="$(previous_tag "????.??.??-????-$STAGE")"
    fi
    if [ -n "$previous" ]; then
        printf '\n## Changes since `%s`\n\n' "$previous"
        git log --format='- %s (%h)' "$previous..HEAD"
    else
        printf '\n## Changes\n\n'
        git log --format='- %s (%h)' --max-count=20
    fi
    echo
    cat "$here/first-start.md"
}

case "$STAGE" in
    '') kind=(--latest --title "SuperJX $DISPLAY_VERSION") ;;
    preprod) kind=(--prerelease --latest=false --title "SuperJX $DISPLAY_VERSION (pre-release)") ;;
    *)
        echo "::error::a build of the stream '$STAGE' is not published"
        exit 1
        ;;
esac

# RQ-CIN-014: one workflow only gives the manual, which then has the version in its name
files=("$ARCHIVE")
if [ -n "${MANUAL:-}" ]; then
    named="$(dirname "$notes")/SuperJX-$DISPLAY_VERSION-User-Manual.pdf"
    cp "$MANUAL" "$named"
    files+=("$named")
fi

if ! gh release view "$FULL_VERSION" >/dev/null 2>&1; then
    write_notes >"$notes"
    # Another workflow of this commit can make it at the same time: the next command tells whether there is a release
    gh release create "$FULL_VERSION" --target "$GITHUB_SHA" "${kind[@]}" --notes-file "$notes" ||
        echo "::notice::the release was not made here; another workflow may have made it"
fi
gh release upload "$FULL_VERSION" "${files[@]}" --clobber
