# ADR-CIN-001: Continuous integration workflow

## Status
Accepted

## Context
A change must be checked on Windows at each push (RQ-CIN-001), without outdated checks (RQ-CIN-003), with all its tests (RQ-CIN-004) and readable failures (RQ-CIN-005), at a limited price
(RQ-CIN-006) and without rights (RQ-CIN-007). Linux and macOS are deferred by the owner (RQ-CIN-002). The repository is private and belongs to a personal account.

The Xplorer editor (same owner, AGPL-3.0) has a continuous integration with the same tools. Its CI files are not in the
copy of `0.facts/`, so they have no `FACT` identifier: they are cited by path, in `xplorereditor` at commit 3345327.

| Taken from Xplorer | Where |
|---|---|
| Bounded number of parallel compilations: without a bound, a compiler was stopped there for lack of memory | `.github/actions/build-app/action.yml` |
| `permissions: contents: read` | `.github/workflows/windows-x64-release-canary.yml` |

Not kept: its 17 workflows with their generator, version numbers, archives, publication and debug builds.

## Decision

### DEC-CIN-001: Single GitHub Actions workflow with one job
- **Statement**: The continuous integration SHALL use one GitHub Actions workflow with one Windows job, for checking a commit with the commands of the project.
- **Rationale**: Choice of the owner for GitHub Actions, then for Windows alone. The commands are those of `CONTRIBUTING.md`, so a failure can be reproduced by hand. The test presets already print the output of the failed tests, so the log needs nothing more. No list of systems before a second one is needed (RQ-CIN-001, RQ-CIN-005).

### DEC-CIN-002: Push event with one group per branch
- **Statement**: The workflow SHALL use the pushes to all the branches, without the event `pull_request`, in one concurrency group per event and branch, for checking a commit once.
- **Rationale**: GitHub shows the results of a commit in its pull request. With both events, each push to an open pull request would be paid twice. The group cancels the previous check (RQ-CIN-001, RQ-CIN-003).

### DEC-CIN-003: Exclusion list of files without effect
- **Statement**: The workflow SHALL use a list of ignored paths for not running on documentation, decisions, plans and skills.
- **Rationale**: Many commits of the project change these files only. A list of exclusions: a new kind of file starts a check. The tests read `agnos-process/0.facts/`, `agnos-process/1.requirements/`, `DEPENDENCIES.md` and `third_party/`, which therefore are not ignored (RQ-CIN-001, RQ-CIN-006).

### DEC-CIN-004: Named system image
- **Statement**: The job SHALL use the image `windows-2022`, for changing compiler only by a commit.
- **Rationale**: The label `windows-latest` changes when GitHub decides, and a new warning would break the build (RQ-BLD-005). `windows-2022` has Visual Studio 2022, the oldest one that `CONTRIBUTING.md` accepts. Read on 2026-12-25 in <https://github.com/actions/runner-images>.

### DEC-CIN-005: Plugin preset alone
- **Statement**: The job SHALL use the `plugin` preset alone, for checking all the code with one build.
- **Rationale**: `plugin` includes the tests of `core`. The independence of the lower layers (RQ-BLD-003) is checked by the clean copy of `core`, before each commit of a task.

### DEC-CIN-006: Counts of the CTest report
- **Statement**: The test steps SHALL use the counts `skipped` and `disabled` of the JUnit report of CTest, searched by one command, for refusing a check whose tests did not all run.
- **Rationale**: The presets already refuse an empty list (`noTestsAction`) and CTest a missing program, but not these two cases. One `grep` was tried on three reports: complete accepted, skipped and disabled refused; a script of its own is not needed (RQ-CIN-004).

### DEC-CIN-007: Time limit of the job
- **Statement**: The job SHALL use a limit of 40 minutes for bounding the price of a blocked check.
- **Rationale**: Windows is not measured; 15 to 25 minutes are assumed, from 11 min 37 s here on Linux for both presets with two compilations at a time. To be lowered on the real times (RQ-CIN-006).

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
  - A break of macOS is not seen, and one of Linux is seen by the cloud sessions only.
  - A branch is checked as pushed, not merged with `dev`: a conflict of meaning is seen on `dev`, after the merge.
  - After a push of ignored files only, the last commit has no result; the previous one holds it.
  - `windows-2022` will be withdrawn one day; no date was found.
  - If the repository becomes public, the pull requests of forks will need a requirement, and the standard systems become free.

Estimated price of a push, with or without a pull request: 15 to 25 minutes of Windows, 0.15 to 0.25 USD. The time is an
assumption, to be replaced by a real one. The 12 USD per month of GitHub Free would pay 48 to 80 pushes.

## Alternatives Considered
- **Linux and macOS too**: 0.23 to 0.34 USD per push with Linux, 0.85 to 1.58 USD per merge with macOS; deferred by the owner.
- **Pull requests, with pushes to `dev` and `main` only**: checks the merge, but a session branch without pull request would have no check.
- **`windows-2025`**: newer compiler, but Visual Studio 2022 would no longer be checked.
- **Test logs kept as files**: the log of the check already has the output of the failed tests.
- **Debug builds**: twice the price, without a requirement that asks for them.

## Diagram

```mermaid
classDiagram
    class Workflow {
        rights: read the source code
        group: event and branch
    }
    class Job {
        image: windows-2022
        limit: 40 minutes
    }
    class Preset {
        plugin
    }
    class Report["Report of CTest"] {
        skipped
        disabled
    }
    Workflow --> "1" Job : starts
    Job --> "1" Preset : builds and tests
    Preset --> "1" Report : CTest writes
```

```mermaid
sequenceDiagram
    participant Dev as Developer
    participant GH as GitHub
    participant W as Windows
    Dev->>GH: push to a branch
    alt only ignored files
        GH-->>Dev: no check
    else
        GH->>GH: cancel the previous check of the branch
        GH->>W: plugin with MSVC
        W-->>GH: result and log
        GH-->>Dev: result on the commit and in its pull request
    end
```
