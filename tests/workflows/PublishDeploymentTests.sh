#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Publication of an archive and notes of the release, on a repository made here and with a false `gh`, which only writes what it is
# asked (RQ-CIN-008, RQ-CIN-009, RQ-CIN-011, DEC-CIN-013).
# Usage: PublishDeploymentTests.sh <path of publish-deployment.sh>
# shellcheck disable=SC2016 # The quotes of Markdown in the notes
set -uo pipefail

script="$1"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
failures=0

# RQ-CIN-011: compares a result with the expected one
check() { # <label> <expected> <actual>
    if [ "$2" = "$3" ]; then
        echo "ok    $1"
    else
        echo "FAIL  $1: expected '$2', got '$3'"
        failures=$((failures + 1))
    fi
}

# DEC-CIN-013: the false `gh`. $GH_RELEASE is empty without a release; $GH_FAILS names the command that fails
mkdir "$work/tools"
cat >"$work/tools/gh" <<'TOOL'
#!/usr/bin/env bash
echo "$*" >>"$GH_LOG"
case "$2" in
    view) [ -n "$GH_RELEASE" ] ;;
    create)
        while [ $# -gt 0 ]; do [ "$1" = --notes-file ] && cp "$2" "$GH_NOTES"; shift; done
        [ "$GH_FAILS" != create ] ;;
    upload) [ "$GH_FAILS" != upload ] ;;
esac
TOOL
chmod +x "$work/tools/gh"
export PATH="$work/tools:$PATH" GH_LOG="$work/log" GH_NOTES="$work/notes"

# RQ-CIN-011: a commit of a known date
commit() { # <date> <subject>
    GIT_COMMITTER_DATE="$1" git -c user.name=Test -c user.email=test@example.invalid -c commit.gpgsign=false \
        commit -q --allow-empty -m "$2"
}

# RQ-CIN-008: runs the script for the current commit
publish() { # <display version> <stage> [release] [failing command] [manual]
    : >"$GH_LOG" && rm -f "$GH_NOTES"
    GH_RELEASE="${3:-}" GH_FAILS="${4:-}" ARCHIVE=/archives/one.zip MANUAL="${5:-}" DISPLAY_VERSION="$1" FULL_VERSION="$1${2:+-$2}" STAGE="$2" \
        GITHUB_SHA="$(git rev-parse HEAD)" RUNNER_TEMP="$work" bash "$script" >"$work/output" 2>&1
}

# RQ-CIN-011: number of lines of the notes with a text
in_notes() { grep -cF -- "$1" "$GH_NOTES"; }

# RQ-CIN-008: number of requests to `gh` with a text
asked() { grep -cF -- "$1" "$GH_LOG"; }

mkdir "$work/repository" && cd "$work/repository" || exit 1
git init -q -b main
commit '2026-01-01T10:00:00+00:00' 'feat: first release'
git tag 2026.01.01-1000
git checkout -q -b dev
commit '2026-01-02T10:00:00+00:00' 'feat: first pre-release'
git tag 2026.01.02-1000-preprod
commit '2026-01-03T10:00:00+00:00' 'fix: second pre-release'

echo "GIVEN a commit of dev without a release"
publish 2026.01.03-1000 preprod
check "THEN it succeeds" 0 "$?"
check "THEN one pre-release is made for this commit, which is not the latest release" 1 \
    "$(grep -c "^release create 2026.01.03-1000-preprod .*--target $(git rev-parse HEAD) .*--prerelease --latest=false" "$GH_LOG")"
check "THEN the archive is added, in place of an earlier one" 1 \
    "$(asked 'release upload 2026.01.03-1000-preprod /archives/one.zip --clobber')"
check "THEN the notes say that it is not a production release" 1 "$(in_notes 'not a production release')"
check "THEN the changes start at the previous pre-release" 1 "$(in_notes '## Changes since `2026.01.02-1000-preprod`')"
check "THEN they have the new commit" 1 "$(in_notes '- fix: second pre-release (')"
check "THEN they do not have the earlier one" 0 "$(in_notes '- feat: first pre-release (')"
for text in '### Windows' '### macOS' '### Linux' 'VST3' 'Run anyway' 'Open Anyway' 'chmod +x'; do
    check "THEN the notes explain the first start: $text" yes "$([ "$(in_notes "$text")" -gt 0 ] && echo yes)"
done

echo "GIVEN a commit of dev that has a release"
publish 2026.01.03-1000 preprod exists
check "THEN it succeeds" 0 "$?"
check "THEN no second release is made" 0 "$(asked 'release create')"
check "THEN the archive is added" 1 "$(asked 'release upload')"

echo "GIVEN another workflow that makes the release at the same time"
publish 2026.01.03-1000 preprod '' create
check "THEN the archive is added all the same" "0 1" "$? $(asked 'release upload')"

echo "GIVEN the workflow that also gives the manual"
echo manual >"$work/SuperJX-User-Manual.pdf"
publish 2026.01.03-1000 preprod exists '' "$work/SuperJX-User-Manual.pdf"
check "THEN it succeeds" 0 "$?"
check "THEN the archive and the manual, with its version, are added together" 1 \
    "$(grep -c '^release upload 2026.01.03-1000-preprod /archives/one.zip .*/SuperJX-2026.01.03-1000-User-Manual.pdf --clobber$' "$GH_LOG")"

echo "GIVEN a manual that is missing"
publish 2026.01.03-1000 preprod exists '' "$work/none.pdf"
check "THEN it fails, and nothing is asked to GitHub" "1 0" "$? $(wc -l <"$GH_LOG" | tr -d ' ')"

echo "GIVEN an archive that cannot be added"
if publish 2026.01.03-1000 preprod '' upload; then result=succeeds; else result=fails; fi
check "THEN it fails" fails "$result"

echo "GIVEN the merge of dev into main"
git tag 2026.01.03-1000-preprod
git checkout -q main
GIT_COMMITTER_DATE='2026-01-04T10:00:00+00:00' git -c user.name=Test -c user.email=test@example.invalid -c commit.gpgsign=false \
    merge -q --no-ff -m 'Merge dev' dev
git tag 2026.01.04-1000
publish 2026.01.04-1000 ''
check "THEN it succeeds" 0 "$?"
check "THEN one release is made, the latest one" 1 "$(grep -c '^release create 2026.01.04-1000 .*--latest ' "$GH_LOG")"
check "THEN it is not a pre-release" 0 "$(asked '--prerelease')"
check "THEN the notes name the pre-release that it promotes" 1 "$(in_notes 'Promotes the pre-release `2026.01.03-1000-preprod`')"
check "THEN the changes start at the previous release" 1 "$(in_notes '## Changes since `2026.01.01-1000`')"
check "THEN they have the commits of both pre-releases" 2 "$(grep -c '^- .* pre-release (' "$GH_NOTES")"

echo "GIVEN a first release, without any earlier tag"
git checkout -q --orphan alone && commit '2026-02-01T10:00:00+00:00' 'feat: alone'
publish 2026.02.01-1000 ''
check "THEN the notes have its commits" "0 1 1" "$? $(grep -cx '## Changes' "$GH_NOTES") $(in_notes '- feat: alone (')"

echo "GIVEN a build of a feature branch"
publish 2026.01.03-1000 canary
check "THEN it is refused, and nothing is asked to GitHub" "1 0" "$? $(wc -l <"$GH_LOG" | tr -d ' ')"

cd / || exit 1
echo "$failures failure(s)"
[ "$failures" -eq 0 ]
