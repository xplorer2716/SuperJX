#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Derivation of the version, on repositories whose commit has a known date (RQ-BLD-009, DEC-BLD-007).
# Adapted from the Xplorer editor, same owner and licence: .github/actions/resolve-version/tests/ of XplorerEditor, commit
# 3345327. Usage: ResolveVersionTests.sh <path of resolve-version.sh>
set -uo pipefail

script="$1"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
failures=0

# RQ-BLD-009: compares a result with the expected one
check() { # <label> <expected> <actual>
    if [ "$2" = "$3" ]; then
        echo "ok    $1"
    else
        echo "FAIL  $1: expected '$2', got '$3'"
        failures=$((failures + 1))
    fi
}

# RQ-BLD-009: goes into a repository with one commit; its author date is another one, which must not be read
commit_at() { # <committer date>
    local folder
    folder="$(mktemp -d -p "$work")"
    cd "$folder" || exit 1
    git init -q
    GIT_AUTHOR_DATE='2001-01-01T00:00:00+00:00' GIT_COMMITTER_DATE="$1" \
        git -c user.name=Test -c user.email=test@example.invalid -c commit.gpgsign=false \
        commit -q --allow-empty -m test
}

# RQ-BLD-009: one output of the script for a reference
output() { # <reference> <name>
    env -u GITHUB_OUTPUT GITHUB_REF="$1" bash "$script" 2>/dev/null | sed -n "s/^$2=//p"
}

echo "GIVEN a commit of 2026-08-09 at 07:05 UTC, whose fields all start with a zero"
commit_at '2026-08-09T07:05:30+00:00'
check "WHEN built on dev THEN numeric" '2026.8.9.705' "$(output refs/heads/dev numeric)"
check "WHEN built on dev THEN display" '2026.08.09-0705' "$(output refs/heads/dev display)"
check "WHEN built on dev THEN full" '2026.08.09-0705-preprod' "$(output refs/heads/dev full)"
check "WHEN built on dev THEN stage" 'preprod' "$(output refs/heads/dev stage)"
check "WHEN built on dev THEN timestamp" '2026-08-09T07:05:30Z' "$(output refs/heads/dev timestamp)"
check "WHEN built on main THEN no ending" '2026.08.09-0705' "$(output refs/heads/main full)"
check "WHEN built from a release tag THEN no ending" '2026.08.09-0705' "$(output refs/tags/2026.08.09-0705 full)"
check "WHEN built from a feature branch THEN canary" '2026.08.09-0705-canary' "$(output refs/heads/feature/BLD full)"
check "WHEN built from a pull request THEN canary" '2026.08.09-0705-canary' "$(output refs/pull/12/merge full)"
check "WHEN built without a reference THEN local" '2026.08.09-0705-local' "$(output '' full)"

echo "GIVEN a commit at midnight"
commit_at '2026-01-01T00:00:00+00:00'
check "THEN the last number is 0" '2026.1.1.0' "$(output refs/heads/main numeric)"

echo "GIVEN the same instant written in three time zones"
for date in '2026-12-28T17:40:07+00:00' '2026-12-29T01:40:07+08:00' '2026-12-28T10:40:07-07:00'; do
    commit_at "$date"
    check "WHEN written $date THEN the same version" '2026.12.28-1740-preprod' "$(output refs/heads/dev full)"
    check "WHEN written $date THEN the same timestamp" '2026-12-28T17:40:07Z' "$(output refs/heads/dev timestamp)"
done

cd / || exit 1
echo "$failures failure(s)"
[ "$failures" -eq 0 ]
