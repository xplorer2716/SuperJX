# ADR-CIN-002: Delivery streams

## Status
Accepted

## Context
The owner asked on 2026-12-28 for the release system of Xplorer, and chose its 15 workflows in place of the single check of
ADR-CIN-001: checks on three systems (RQ-CIN-001), pre-releases of `dev` (RQ-CIN-008), releases of `main` on request
(RQ-CIN-009), with the version of ADR-BLD-002. SuperJX differs by its two deliverables, its private repository and its
stricter rules on skipped tests (RQ-CIN-004), rights (RQ-CIN-007) and cancellation (RQ-CIN-003).

This decision replaces DEC-CIN-001, DEC-CIN-002, DEC-CIN-004 and DEC-CIN-005. DEC-CIN-003 (ignored files), DEC-CIN-006 (counts of
the tests), DEC-CIN-007 (40 minutes) and DEC-CIN-008 (no cache) stay and apply to each workflow; DEC-CIN-009 (hashes) is
extended by DEC-CIN-015. The files of Xplorer are cited by path, at commit 3345327.

| Taken from Xplorer | Where |
|---|---|
| Matrix and generator of the workflows | `juce/tools/generate_workflows.py` |
| Build, archive, publication, macOS capture | `.github/actions/` |
| Tag of a release | `.github/workflows/cut-deployment.yml` |

| Gap found by the comparison | SuperJX today |
|---|---|
| Version derived from the commit, shown everywhere | `0.1.0`, never changed nor shown |
| About and dependencies windows | none |
| Pre-releases, releases, tag, notes | none |
| Archives, AppImage, icon | none |
| Automatic Linux and macOS, Debug | Windows Release only |
| Build, strict warnings, tests, dependencies at fixed versions | already there |

## Decision

### DEC-CIN-010: Generated workflow files
- **Statement**: The continuous integration SHALL use one workflow file for each system, configuration and stream, written by the script `tools/workflows/generate_workflows.py`, for giving each result a name that says what was built.
- **Rationale**: 15 files: six canary, six preprod, three prod (FACT-XPR-027, FACT-XPR-028). A matrix or a reusable workflow gives a less readable name. A test fails if a file differs from what the script writes. `ci.yml` goes.

### DEC-CIN-011: Composite actions for the common steps
- **Statement**: The workflows SHALL use the local actions `resolve-version`, `build-app`, `package-deployment`, `publish-deployment` and `screenshot-macos-app` for writing each step once.
- **Rationale**: Same split as Xplorer. `build-app` keeps the refusal of skipped tests (DEC-CIN-006) and the limit of three compilations at a time.

### DEC-CIN-012: Tag pushed by the cut-deployment workflow
- **Statement**: The workflow `cut-deployment` SHALL use the secret `CUT_DEPLOYMENT`, a personal token of the owner limited to this repository, for pushing the tag that starts the three production workflows.
- **Rationale**: GitHub starts no workflow for a tag pushed with the ordinary token (FACT-XPR-036). The token needs the right to write the contents only. Only the owner can create it.

### DEC-CIN-013: GitHub release shared by the workflows of a commit
- **Statement**: The publishing workflows SHALL use one release per commit, created by the first one with `--target` and the hash of the commit, for gathering their archives.
- **Rationale**: Losing the race of the creation is not a fault; failing to add the archive is. Xplorer gives no target: its tag could designate a newer commit of `dev` (RQ-CIN-008).

### DEC-CIN-014: Named system images of the matrix
- **Statement**: The workflows SHALL use the images `windows-2022`, `macos-26` and `ubuntu-22.04` for building.
- **Rationale**: A program linked on Ubuntu 22.04 starts on newer distributions, not the reverse (FACT-XPR-030). Its compiler, GCC 11, is older than the GCC 13 used until now: TASK-CIN-006 shows whether it accepts the code. If not, the owner chooses between a correction of the code and `ubuntu-24.04`. `macos-26` replaces the moving `macos-latest` of Xplorer (RQ-BLD-005).

### DEC-CIN-015: Hash for each third-party action
- **Statement**: The workflows SHALL use `actions/checkout`, `actions/upload-artifact` and `actions/attest-build-provenance` only, each given by the hash of a release, with the rights written in each file, for limiting what third-party code can do.
- **Rationale**: Extends DEC-CIN-009 to the two actions that the deliveries need (RQ-CIN-007, RQ-CIN-012).

### DEC-CIN-016: AppImage for the Linux program
- **Statement**: The archive of Linux SHALL use an AppImage made by `appimagetool` 1.9.0, whose checksum is verified, for the standalone program.
- **Rationale**: One file that starts without installing libraries (RQ-CIN-010). Xplorer does not verify the checksum. The tool downloads its launcher from an address without a version: accepted, as in Xplorer.

### DEC-CIN-017: Events of the three streams
- **Statement**: The workflows SHALL use the push for the canary, the push and the pull request to `dev` for the preprod, and the tag for the prod, with a concurrency group that cancels only what publishes nothing, for starting each stream.
- **Rationale**: Same events as Xplorer (FACT-XPR-019). A push to a branch with an open pull request starts twelve workflows: they check the branch and the merged code (RQ-CIN-001, RQ-CIN-003).

### DEC-CIN-018: Seven days of storage for the run archives
- **Statement**: The workflows SHALL use a retention of 7 days for the files that they keep with a run, for not filling the storage of the account.
- **Rationale**: Asked by the owner (2026-12-28). GitHub keeps them 90 days otherwise. A push keeps about 140 MB, of which 79 for Linux in Debug, and a private repository shares 500 MB with the others of the account: once it was full, every check failed (TASK-CIN-006). The archives of a release are not concerned (RQ-CIN-008, RQ-CIN-009).

## Consequences
- **Easier**: trying a change on the three systems; giving a tester a program; publishing in one click.
- **Harder**: 17 workflow files instead of one, though only the script and the actions are edited by hand.
- **Constrained**:
  - The first release needs `dev` merged into `main`, which holds the initial commit only, and the secret `CUT_DEPLOYMENT`.
  - While the repository is private, its releases are visible only to those who can read it, and the branch `main` cannot be protected with GitHub Free.
  - Real price: none, since the repository is public (TASK-CIN-006). Were it private again, estimated prices, from the times of ADR-CIN-001 and supposing that Debug takes as long as Release:

| Event | Workflows | Price |
|---|---|---|
| Push to a feature branch | 6 | about 1.10 USD |
| Push to a branch with an open pull request to `dev` | 12 | about 2.20 USD |
| Merge into `dev` | 6 | about 1.10 USD |
| Production release | 3 | about 0.55 USD |

The 12 USD per month of GitHub Free would pay about 11 pushes, or 5 with an open pull request. A public repository pays nothing: the owner made it public on 2026-12-28.

## Alternatives Considered
- **Release builds only, with the check of ADR-CIN-001 kept**: about 0.55 USD per publication; refused by the owner, who wants the same system as Xplorer.
- **Production only**: nothing to try before a release; refused by the owner.
- **Publication at each merge into `main`**: a merge would become a public release without a decision.
- **Promotion of the files of the pre-release**: ships what was tested, but the program would show `-preprod`.
- **Paid signature**: refused by the owner for Xplorer, for its yearly price.

## Diagram

```mermaid
classDiagram
    class Generator["generate_workflows.py"]
    class Workflow {
        system, architecture
        configuration
        stream
    }
    class Action["Local action"]
    class Archive {
        VST3 plugin
        standalone program
        licence
    }
    class Release["GitHub release"] {
        tag
        notes
    }
    class Cut["cut-deployment"]
    Generator --> "15" Workflow : writes
    Workflow --> "4..5" Action : calls
    Workflow --> "1" Archive : makes
    Archive "3..6" --> "1" Release : attached to
    Cut --> Release : sets the tag of
```

```mermaid
sequenceDiagram
    participant Dev as Developer
    participant GH as GitHub
    participant W as Workflows
    participant R as Releases
    Dev->>GH: push to feature/XXX
    GH->>W: 6 canary
    W-->>Dev: results and files of the run
    Dev->>GH: merge into dev
    GH->>W: 6 preprod
    W->>R: pre-release, 6 archives
    Dev->>GH: merge dev into main
    Note over GH: nothing starts
    Dev->>GH: cut-deployment on main
    GH->>GH: tag of the version
    GH->>W: 3 prod
    W->>R: latest release, 3 archives
```
