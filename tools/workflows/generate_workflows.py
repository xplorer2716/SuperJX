#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Writes the 15 delivery workflows of .github/workflows/ (RQ-CIN-001, RQ-CIN-008, RQ-CIN-009, DEC-CIN-010).

One file for each system, configuration and stream: its name is that of the workflow and of the job, so that a result says
what was built. What the workflows do is in the local actions of .github/actions/ (DEC-CIN-011).

Adapted from the Xplorer editor, same owner and licence: juce/tools/generate_workflows.py of XplorerEditor, commit 3345327.

    python tools/workflows/generate_workflows.py            writes the files
    python tools/workflows/generate_workflows.py --check    fails if a file differs
"""
import argparse
import pathlib
import sys

WORKFLOWS = pathlib.Path(__file__).resolve().parents[2] / ".github" / "workflows"
COMMAND = "python tools/workflows/generate_workflows.py"

# Named images: the compiler changes only by a commit. A program linked on Ubuntu 22.04 starts on newer distributions, not the
# reverse (DEC-CIN-014)
PLATFORMS = [
    ("windows", "x64", "windows-2022"),
    ("macos", "arm64", "macos-26"),
    ("linux", "x64", "ubuntu-22.04"),
]

# Configurations of each stream (DEC-CIN-010)
STREAMS = {
    "canary": ("debug", "release"),
    "preprod": ("debug", "release"),
    "prod": ("release",),
}

# Highest price of a workflow (RQ-CIN-006, DEC-CIN-007)
TIMEOUT_MINUTES = 40

# GitHub would keep the files of a run 90 days, and fill the storage of the account (DEC-CIN-018)
RETENTION_DAYS = 7

# Actions of GitHub, at the commit of a release (RQ-CIN-007, DEC-CIN-015)
CHECKOUT_ACTION = "actions/checkout@3d3c42e5aac5ba805825da76410c181273ba90b1 # v7.0.1"
UPLOAD_ACTION = "actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9 # v7.0.2"
ATTEST_ACTION = "actions/attest-build-provenance@4d101475d8b20a2381f78447822ac1eab6504dd8 # v4.2.2"

# Files that neither the build nor the tests read (RQ-CIN-001, DEC-CIN-003). Not agnos-process/0.facts nor
# agnos-process/1.requirements nor DEPENDENCIES.md: tests read them; nor docs/manual and its pictures, which are delivered (RQ-CIN-014).
IGNORED_PATHS = [
    ".claude/**",
    ".github/ISSUE_TEMPLATE/**",
    ".github/PULL_REQUEST_TEMPLATE.md",
    "agnos-process/2.architecture/**",
    "agnos-process/3.plan/**",
    "agnos-process/AGNOS-GETTING-STARTED.md",
    "agnos-process/_sessionstate/**",
    "agnos-process/process.idx.md",
    "agnos-process/project-rules.md",
    "docs/architecture.md",
    "docs/host-trial.md",
    "docs/images/architecture/**",
    "docs/mockup/**",
    "AGENTS.md",
    "CHANGELOG.md",
    "CLAUDE.md",
    "CODE_OF_CONDUCT.md",
    "CONTRIBUTING.md",
    "README.md",
    "SECURITY.md",
    "SUPPORT.md",
]

HEADER = f"""\
# Written by tools/workflows/generate_workflows.py (DEC-CIN-010). Change the script, then run it:
# {COMMAND}
"""

# Each push to dev publishes, so none replaces another; a newer push replaces the check of a pull request
# (RQ-CIN-003, DEC-CIN-017)
CONCURRENCY = {
    "canary": """
# A newer push replaces the check of the previous one (RQ-CIN-003)
concurrency:
  group: ${{ github.workflow }}-${{ github.ref }}
  cancel-in-progress: true
""",
    "preprod": """
# A newer push replaces the check of a pull request, never a publication (RQ-CIN-003)
concurrency:
  group: ${{ github.workflow }}-${{ github.event_name == 'push' && github.sha || github.ref }}
  cancel-in-progress: ${{ github.event_name == 'pull_request' }}
""",
    "prod": "",
}

# The rights that each stream needs (RQ-CIN-007, DEC-CIN-015)
READ_ONLY = "  contents: read\n"
PUBLISH_RIGHTS = "  contents: write\n  id-token: write\n  attestations: write\n"

VERSION = """
      - id: version
        uses: ./.github/actions/resolve-version
"""

# A tag set by hand could be anything (RQ-CIN-009)
TAG_CHECK = """
      - name: Refuse a tag that is not the version of its commit
        shell: bash
        env:
          TAG: ${{ github.ref_name }}
          VERSION: ${{ steps.version.outputs.display }}
        run: |
          if [ "$TAG" != "$VERSION" ]; then
            echo "::error::The tag $TAG is not the version of its commit, $VERSION: use cut-deployment"
            exit 1
          fi
"""

# Before the build, which is much longer: a manual that cannot be made stops the delivery at once (RQ-CIN-014, DEC-DOC-008)
MANUAL = """
      - id: manual
        uses: ./.github/actions/make-manual
        with:
          version: ${{ steps.version.outputs.full }}
"""

BUILD = """
      - id: build
        uses: ./.github/actions/build-app
        with:
          configuration: @BUILD_CONFIGURATION@
          version-numeric: ${{ steps.version.outputs.numeric }}
          version-full: ${{ steps.version.outputs.full }}
          version-timestamp: ${{ steps.version.outputs.timestamp }}

      - id: package
        uses: ./.github/actions/package-deployment
        with:
          artefacts: ${{ steps.build.outputs.artefacts }}
          version: ${{ steps.version.outputs.display }}
          system: @SYSTEM@
          architecture: @ARCHITECTURE@
          configuration: @CONFIGURATION@
          manual: ${{ steps.manual.outputs.manual }}
"""

# The archive is already compressed: it is kept as it is, under its own name
KEEP = """
      - name: Keep the archive with this run
@CONDITION@        uses: @UPLOAD@
        with:
          path: ${{ steps.package.outputs.archive }}
          archive: false
          if-no-files-found: error
          retention-days: @RETENTION@
"""
PULL_REQUEST_ONLY = "        if: github.event_name == 'pull_request'\n"
PUSH_ONLY = "        if: github.event_name == 'push'\n"

# GitHub gives no attestation to a private repository of a personal account (RQ-CIN-012)
PUBLISH = """
      - name: Attest the origin of the archive
        if: github.event_name == 'push' && !github.event.repository.private
        uses: @ATTEST@
        with:
          subject-path: ${{ steps.package.outputs.archive }}

      - name: Publish the archive
@CONDITION@        uses: ./.github/actions/publish-deployment
        with:
          archive: ${{ steps.package.outputs.archive }}
@MANUAL@          version-display: ${{ steps.version.outputs.display }}
          version-full: ${{ steps.version.outputs.full }}
          stage: ${{ steps.version.outputs.stage }}
          token: ${{ github.token }}
"""

MANUAL_INPUT = "          manual: ${{ steps.manual.outputs.manual }}\n"

# A program can be built without a fault and stop at its start (RQ-CIN-013)
START = """
      - id: start
        uses: ./.github/actions/screenshot-macos-app
        with:
          artefacts: ${{ steps.build.outputs.artefacts }}

      - name: Keep the picture with this run
        uses: @UPLOAD@
        with:
          path: ${{ steps.start.outputs.picture }}
          archive: false
          if-no-files-found: error
          retention-days: @RETENTION@
"""


def ignored_paths() -> str:
    """Files whose change alone starts nothing (RQ-CIN-001, DEC-CIN-003)."""
    return "    paths-ignore:\n" + "".join(f"      - {path}\n" for path in IGNORED_PATHS)


def events(stage: str) -> str:
    """Events that start a stream (RQ-CIN-001, RQ-CIN-008, RQ-CIN-009, DEC-CIN-017)."""
    if stage == "prod":
        digits = {count: "[0-9]" * count for count in (2, 4)}
        return f"  push:\n    tags:\n      - '{digits[4]}.{digits[2]}.{digits[2]}-{digits[4]}'\n"
    if stage == "preprod":
        return "".join(f"  {event}:\n    branches: [dev]\n{ignored_paths()}" for event in ("push", "pull_request"))
    return f"  push:\n    branches-ignore: [dev, main]\n{ignored_paths()}"


def checkout(stage: str) -> str:
    """Step that gets the sources, with all the commits where the changes of a release are listed (RQ-CIN-011)."""
    step = f"      - uses: {CHECKOUT_ACTION}\n        with:\n          persist-credentials: false\n"
    if stage != "canary":
        step += "          fetch-depth: 0\n"
    return step


def deliver(stage: str) -> str:
    """Steps after the archive: kept with the run, or published (RQ-CIN-001, RQ-CIN-008, RQ-CIN-009, DEC-CIN-013)."""
    if stage == "canary":
        return KEEP.replace("@CONDITION@", "")
    if stage == "prod":
        return PUBLISH.replace("@CONDITION@", "")
    return KEEP.replace("@CONDITION@", PULL_REQUEST_ONLY) + PUBLISH.replace("@CONDITION@", PUSH_ONLY)


def workflow(system: str, architecture: str, image: str, configuration: str, stage: str) -> tuple[str, str]:
    """Name and text of one workflow (DEC-CIN-010)."""
    name = f"{system}-{architecture}-{configuration}-{stage}"
    steps = checkout(stage) + VERSION
    if stage == "prod":
        steps += TAG_CHECK
    steps += MANUAL + BUILD + deliver(stage)
    if (system, configuration, stage) == ("macos", "debug", "canary"):
        steps += START
    values = {
        "@BUILD_CONFIGURATION@": configuration.capitalize(),
        "@CONFIGURATION@": configuration,
        "@SYSTEM@": system,
        "@ARCHITECTURE@": architecture,
        "@UPLOAD@": UPLOAD_ACTION,
        "@ATTEST@": ATTEST_ACTION,
        "@RETENTION@": str(RETENTION_DAYS),
        # One workflow only adds the manual to the release (DEC-DOC-008)
        "@MANUAL@": MANUAL_INPUT if (system, configuration) == ("linux", "release") else "",
    }
    for mark, value in values.items():
        steps = steps.replace(mark, value)
    text = (
        f"{HEADER}name: {name}\n\non:\n{events(stage)}\n"
        f"permissions:\n{READ_ONLY if stage == 'canary' else PUBLISH_RIGHTS}{CONCURRENCY[stage]}\n"
        f"jobs:\n  {name}:\n    name: {system} {architecture} {configuration.capitalize()} ({stage})\n"
        f"    runs-on: {image}\n    timeout-minutes: {TIMEOUT_MINUTES}\n    steps:\n{steps}"
    )
    return name, text


def generate() -> dict[str, str]:
    """Text of each file, by file name (DEC-CIN-010)."""
    files = {}
    for system, architecture, image in PLATFORMS:
        for stage, configurations in STREAMS.items():
            for configuration in configurations:
                name, text = workflow(system, architecture, image, configuration, stage)
                files[f"{name}.yml"] = text
    return files


def main() -> int:
    """Writes the files, or compares them (DEC-CIN-010)."""
    parser = argparse.ArgumentParser(description="Writes the delivery workflows")
    parser.add_argument("--check", action="store_true", help="fail if a file differs from what the script writes")
    check = parser.parse_args().check
    files = generate()
    if not check:
        for name, text in files.items():
            # The same end of line on every system
            (WORKFLOWS / name).write_text(text, encoding="utf-8", newline="\n")
        print(f"{len(files)} workflows written")
        return 0
    different = [
        name
        for name, text in files.items()
        if not (WORKFLOWS / name).is_file() or (WORKFLOWS / name).read_text(encoding="utf-8") != text
    ]
    for name in different:
        print(f"{name} differs: run `{COMMAND}`", file=sys.stderr)
    return 1 if different else 0


if __name__ == "__main__":
    sys.exit(main())
