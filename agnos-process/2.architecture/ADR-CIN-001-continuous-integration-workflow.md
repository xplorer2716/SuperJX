# ADR-CIN-001: Continuous integration workflow

## Status
Accepted

DEC-CIN-001, DEC-CIN-002, DEC-CIN-004 and DEC-CIN-005 are superseded by ADR-CIN-002, and DEC-CIN-009 is extended by it.

## Context
A change must be checked on Windows at each push (RQ-CIN-001), without outdated checks (RQ-CIN-003), with all its tests (RQ-CIN-004) and readable failures (RQ-CIN-005), at a limited price
(RQ-CIN-006) and without rights (RQ-CIN-007). Linux and macOS are checked by hand only (RQ-CIN-002). The repository is private and belongs to a personal account.

The Xplorer editor (same owner, AGPL-3.0) has a continuous integration with the same tools. Its CI files are not in the
copy of `0.facts/`, so they have no `FACT` identifier: they are cited by path, in `xplorereditor` at commit 3345327.

| Taken from Xplorer | Where |
|---|---|
| Bounded number of parallel compilations: without a bound, a compiler was stopped there for lack of memory | `.github/actions/build-app/action.yml` |
| List of the Linux packages, without curl nor WebKit | same file |
| Lower layers built without any graphic package | `.github/workflows/linux-headless-release.yml` |
| `permissions: contents: read` | `.github/workflows/windows-x64-release-canary.yml` |

Not kept: its 17 workflows with their generator, version numbers, archives, publication and debug builds.

## Decision

### DEC-CIN-001: Single GitHub Actions job for the three systems
- **Statement**: The continuous integration SHALL use one GitHub Actions workflow with one job, whose system is Windows for a push and the one chosen in a list for a request by hand, for checking the three systems with the same steps.
- **Rationale**: Choice of the owner for GitHub Actions, then for Windows as the only automatic one. A check has one system, so no matrix is needed. The commands are those of `CONTRIBUTING.md`, so a failure can be reproduced by hand. The test presets already print the output of the failed tests, so the log needs nothing more (RQ-CIN-001, RQ-CIN-002, RQ-CIN-005).

### DEC-CIN-002: Push event with one group per branch
- **Statement**: The workflow SHALL use the pushes to all the branches and the request by hand, without the event `pull_request`, in one concurrency group per event, branch and system, for checking a commit once.
- **Rationale**: GitHub shows the results of a commit in its pull request. With both events, each push to an open pull request would be paid twice. The group cancels the previous check; the system is part of it so that a request for macOS does not cancel one for Linux (RQ-CIN-001, RQ-CIN-002, RQ-CIN-003).

### DEC-CIN-003: Exclusion list of files without effect
- **Statement**: The workflow SHALL use a list of ignored paths for not running on documentation, decisions, plans and skills.
- **Rationale**: Many commits of the project change these files only. A list of exclusions: a new kind of file starts a check. The tests read `agnos-process/0.facts/`, `agnos-process/1.requirements/`, `DEPENDENCIES.md` and `third_party/`, which therefore are not ignored (RQ-CIN-001, RQ-CIN-006).

### DEC-CIN-004: Named system images
- **Statement**: The job SHALL use the images `windows-2022`, `ubuntu-24.04` and `macos-26`, for changing compiler only by a commit.
- **Rationale**: The labels `-latest` change when GitHub decides, and a new warning would break the build (RQ-BLD-005). `windows-2022` has Visual Studio 2022, the oldest one that `CONTRIBUTING.md` accepts; Ubuntu 24.04 is the system of TASK-BLD-003; `macos-26` is the current `macos-latest`. Read on 2026-12-25 in <https://github.com/actions/runner-images>.

### DEC-CIN-005: Plugin preset on every system
- **Statement**: The job SHALL use the `plugin` preset on each system, preceded on Linux only by the `core` preset before any package is installed, for checking all the code and the independence of the lower layers.
- **Rationale**: `plugin` includes the tests of `core`. `core` alone shows that the lower layers need neither a graphic package nor a screen (RQ-BLD-003), which the cheapest system is enough to show; the clean copy of `core` checks it before each commit of a task too.

### DEC-CIN-006: Counts of the CTest report
- **Statement**: The test steps SHALL use the counts `skipped` and `disabled` of the JUnit report of CTest, searched by one command, for refusing a check whose tests did not all run.
- **Rationale**: The presets already refuse an empty list (`noTestsAction`) and CTest a missing program, but not these two cases. One `grep` was tried on three reports: complete accepted, skipped and disabled refused; a script of its own is not needed (RQ-CIN-004).

### DEC-CIN-007: Time limit of the job
- **Statement**: The job SHALL use a limit of 40 minutes for bounding the price of a blocked check.
- **Rationale**: The first two checks on Windows took 14 min 12 s and 17 min 38 s on 2026-12-25; the limit leaves room for a slow machine (RQ-CIN-006).

### DEC-CIN-008: Absence of cache
- **Statement**: The workflow SHALL use no cache, for keeping its first version simple.
- **Rationale**: Downloading JUCE 9.0.7 and Catch2 3.16.1 at their tags took 4.1 s and 0.8 s here, for more than 200 MB: a cache would gain nothing. A compilation cache would gain minutes, but needs another tool and, with MSVC, probably another generator: to be decided on the real times.

### DEC-CIN-009: Checkout action fixed by commit
- **Statement**: The workflow SHALL use one action only, `actions/checkout` of GitHub, given by the full hash of the commit of a release, with a read-only token, for limiting what third-party code can do.
- **Rationale**: A tag can be moved, a hash cannot; advice of <https://docs.github.com/en/actions/reference/security/secure-use> (RQ-CIN-007).

## Consequences
- **Easier**: seeing a break of MSVC from any computer.
- **Harder**: the action and the image are updated by hand.
- **Constrained**:
  - A break of macOS is not seen until someone asks for its check; one of Linux is seen by the cloud sessions too.
  - The button of the request (`Run workflow`) appears once the workflow is on the default branch, `dev`.
  - A branch is checked as pushed, not merged with `dev`: a conflict of meaning is seen on `dev`, after the merge.
  - After a push of ignored files only, the last commit has no result; the previous one holds it.
  - `windows-2022` will be withdrawn one day; no date was found.
  - If the repository becomes public, the pull requests of forks will need a requirement, and the standard systems become free.

Estimated prices. The times are those of the checks of 2026-12-25:

| Event | System | Time | Price |
|---|---|---|---|
| Push, with or without a pull request | Windows | 14 to 20 min | 0.15 to 0.20 USD |
| Request by hand | Linux | 12 min | 0.07 USD |
| Request by hand | macOS | 4 to 5 min | 0.25 to 0.31 USD |

The 12 USD per month of GitHub Free would pay 66 to 80 pushes.

## Alternatives Considered
- **Linux at each push and macOS at each merge**: 0.23 to 0.34 USD per push, 0.85 to 1.58 USD per merge; refused by the owner for now. A later change touches the events only.
- **Linux and macOS in separate workflows, disabled on GitHub**: the state would be in the settings, not in the repository.
- **Pull requests, with pushes to `dev` and `main` only**: checks the merge, but a session branch without pull request would have no check.
- **`windows-2025`**: newer compiler, but Visual Studio 2022 would no longer be checked.
- **Test logs kept as files**: the log of the check already has the output of the failed tests.
- **Debug builds**: twice the price, without a requirement that asks for them.

## Diagram

```mermaid
classDiagram
    class Workflow {
        rights: read the source code
        group: event, branch and system
    }
    class Job {
        system: one of the images
        limit: 40 minutes
    }
    class Image {
        windows-2022
        ubuntu-24.04
        macos-26
    }
    class Preset {
        core
        plugin
    }
    class Report["Report of CTest"] {
        skipped
        disabled
    }
    Workflow --> "1" Job : starts
    Job --> "1" Image : runs on
    Job --> "1..2" Preset : builds and tests
    Preset --> "1" Report : CTest writes
```

```mermaid
sequenceDiagram
    participant Dev as Developer
    participant GH as GitHub
    participant W as Windows
    participant O as Linux or macOS
    Dev->>GH: push to a branch
    alt only ignored files
        GH-->>Dev: no check
    else
        GH->>GH: cancel the previous check of the branch
        GH->>W: plugin with MSVC
        W-->>GH: result and log
        GH-->>Dev: result on the commit and in its pull request
    end
    Dev->>GH: request by hand for one system
    GH->>O: plugin, after core on Linux
    O-->>GH: result and log
```
