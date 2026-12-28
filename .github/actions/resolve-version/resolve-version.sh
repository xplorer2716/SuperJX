#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Derives the version of SuperJX from the commit and from the branch (RQ-BLD-009, DEC-BLD-007).
# Adapted from the Xplorer editor, same owner and licence: .github/actions/resolve-version/ of XplorerEditor, commit 3345327.
#
# It reads nothing but the commit and its reference: neither the clock nor the number of the run. All the workflows of a commit
# then find the same version, and so does a second run.
set -euo pipefail

# A release is built from the tag that cut-deployment sets, not from main
case "${GITHUB_REF:-}" in
    refs/heads/main | refs/tags/*) stage='' ;;
    refs/heads/dev) stage='preprod' ;;
    '') stage='local' ;;
    *) stage='canary' ;;
esac

# Written by Git: the `date` of macOS does not have the options of the one of Linux
commit_date() { TZ=UTC git log -1 --format=%cd --date=format-local:"$1" HEAD; }
read -r year month day time <<<"$(commit_date '%Y %m %d %H%M')"

display="${year}.${month}.${day}-${time}"
# 10# : a number that starts with 0 would be read in base eight
numeric="${year}.$((10#$month)).$((10#$day)).$((10#$time))"
full="${display}${stage:+-$stage}"

{
    echo "numeric=${numeric}"
    echo "display=${display}"
    echo "full=${full}"
    echo "stage=${stage}"
    echo "timestamp=$(commit_date '%Y-%m-%dT%H:%M:%SZ')"
} >>"${GITHUB_OUTPUT:-/dev/stdout}"
echo "Version ${full} (${numeric})" >&2
