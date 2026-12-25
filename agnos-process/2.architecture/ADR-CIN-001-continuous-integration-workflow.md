# ADR-CIN-001: Continuous integration workflow

## Status
Proposed

## Context
A change must be checked on Linux and Windows at each push (RQ-CIN-001) and on macOS at chosen times (RQ-CIN-002), without
outdated checks (RQ-CIN-003), with all its tests (RQ-CIN-004) and readable failures (RQ-CIN-005), at a limited price
(RQ-CIN-006) and without rights (RQ-CIN-007). The repository is private and belongs to a personal account.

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

### DEC-CIN-001: Single GitHub Actions workflow with a matrix
- **Statement**: The continuous integration SHALL use one GitHub Actions workflow with one job repeated on a list of systems, for checking them with the same steps.
- **Rationale**: Choice of the owner for GitHub Actions. The commands are those of `CONTRIBUTING.md`, so a failure can be reproduced by hand. The test presets already print the output of the failed tests, so the log needs nothing more (RQ-CIN-001, RQ-CIN-005).

### DEC-CIN-002: Push event with one group per branch
- **Statement**: The workflow SHALL use the pushes to all the branches, without the event `pull_request`, in one concurrency group per event and branch, for checking a commit once.
- **Rationale**: GitHub shows the results of a commit in its pull request. With both events, each push to an open pull request would be paid twice. The group cancels the previous check (RQ-CIN-001, RQ-CIN-003).

### DEC-CIN-003: Exclusion list of files without effect
- **Statement**: The workflow SHALL use a list of ignored paths for not running on documentation, decisions, plans and skills.
- **Rationale**: Many commits of the project change these files only. A list of exclusions: a new kind of file starts a check. The tests read `agnos-process/0.facts/`, `agnos-process/1.requirements/`, `DEPENDENCIES.md` and `third_party/`, which therefore are not ignored (RQ-CIN-001, RQ-CIN-006).

### DEC-CIN-004: Named system images
- **Statement**: The jobs SHALL use the images `ubuntu-24.04`, `windows-2022` and `macos-26`, for changing compiler only by a commit.
- **Rationale**: The labels `-latest` change when GitHub decides, and a new warning would break the build (RQ-BLD-005). `windows-2022` has Visual Studio 2022, the oldest one that `CONTRIBUTING.md` accepts; Ubuntu 24.04 is the system of TASK-BLD-003; `macos-26` is the current `macos-latest`. Read on 2026-12-25 in <https://github.com/actions/runner-images>.

### DEC-CIN-005: Plugin preset on every system
- **Statement**: The jobs SHALL use the `plugin` preset on each system, preceded on Linux only by the `core` preset before any package is installed, for checking all the code and the independence of the lower layers.
- **Rationale**: `plugin` includes the tests of `core`. `core` alone shows that the lower layers need neither a graphic package nor a screen (RQ-BLD-003), which one system is enough to show, the cheapest one.

### DEC-CIN-006: Counts of the CTest report
- **Statement**: The test steps SHALL use the counts `skipped` and `disabled` of the JUnit report of CTest, searched by one command, for refusing a check whose tests did not all run.
- **Rationale**: The presets already refuse an empty list (`noTestsAction`) and CTest a missing program, but not these two cases. One `grep` was tried on three reports: complete accepted, skipped and disabled refused; a script of its own is not needed (RQ-CIN-004).

### DEC-CIN-007: Time limit of each job
- **Statement**: Each job SHALL use a limit of 40 minutes for bounding the price of a blocked check.
- **Rationale**: About three times the time estimated on Linux, 13 to 15 minutes: here, with two compilations at a time, 10 min 57 s of configuration and build and 40 s of tests for both presets, plus the installation of the packages. Windows and macOS are not measured (RQ-CIN-006).

### DEC-CIN-008: Absence of cache
- **Statement**: The workflow SHALL use no cache, for keeping its first version simple.
- **Rationale**: Downloading JUCE 9.0.7 and Catch2 3.16.1 at their tags took 4.1 s and 0.8 s here, for more than 200 MB: a cache would gain nothing. A compilation cache would gain minutes, but needs another tool and, with MSVC, probably another generator: to be decided on the real times.

### DEC-CIN-009: Checkout action fixed by commit
- **Statement**: The workflow SHALL use one action only, `actions/checkout` of GitHub, given by the full hash of the commit of a release, with a read-only token, for limiting what third-party code can do.
- **Rationale**: A tag can be moved, a hash cannot; advice of <https://docs.github.com/en/actions/reference/security/secure-use> (RQ-CIN-007).

## Consequences
- **Easier**: seeing a break of MSVC or Clang from any computer.
- **Harder**: the action and the images are updated by hand.
- **Constrained**:
  - A branch is checked as pushed, not merged with `dev`: a conflict of meaning is seen on `dev`, after the merge.
  - The request for macOS on a branch (`Run workflow`) appears once the workflow is on the default branch, `dev`.
  - After a push of ignored files only, the last commit has no result; the previous one holds it.
  - `windows-2022` will be withdrawn one day; no date was found.
  - If the repository becomes public, the pull requests of forks will need a requirement, and the standard systems become free.

Estimated price, with the prices of RQ-CIN-006. The times of Windows and macOS are assumptions, to be replaced by real ones:

| Event | Linux | Windows | macOS | Price |
|---|---|---|---|---|
| Push to a session branch, with or without a pull request | 13 to 15 min | 15 to 25 min | - | 0.23 to 0.34 USD |
| Merge into `dev` or `main` | 13 to 15 min | 15 to 25 min | 10 to 20 min | 0.85 to 1.58 USD |
| macOS on request | - | - | 10 to 20 min | 0.62 to 1.24 USD |

With 12 USD per month: for instance 20 pushes and 3 merges, for 7 to 12 USD.

## Alternatives Considered
- **Pull requests, with pushes to `dev` and `main` only**: checks the merge, but a session branch without pull request would have no check.
- **macOS at each push**: more than two thirds of the price of each push.
- **Windows only, without Linux**: about 0.09 USD less per push, but nothing would check the system of the cloud sessions in a clean environment.
- **`windows-2025`**: newer compiler, but Visual Studio 2022 would no longer be checked.
- **Test logs kept as files**: the log of the check already has the output of the failed tests.
- **Script of the skill `linux-checks`**: for Linux only, and it reuses the sources of an earlier build.
- **Debug builds**: twice the price, without a requirement that asks for them.

## Diagram

```mermaid
classDiagram
    class Workflow {
        rights: read the source code
        group: event and branch
    }
    class Job {
        limit: 40 minutes
    }
    class Image {
        ubuntu-24.04
        windows-2022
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
    Workflow --> "1..3" Job : matrix
    Job --> "1" Image : runs on
    Job --> "1..2" Preset : builds and tests
    Preset --> "1" Report : CTest writes
```

```mermaid
sequenceDiagram
    participant Dev as Developer
    participant GH as GitHub
    participant L as Linux
    participant W as Windows
    participant M as macOS
    Dev->>GH: push to a branch
    alt only ignored files
        GH-->>Dev: no check
    else
        GH->>GH: cancel the previous check of the branch
        par
            GH->>L: core, packages, plugin
            L-->>GH: result and log
        and
            GH->>W: plugin with MSVC
            W-->>GH: result and log
        and on dev and main only
            GH->>M: plugin with Clang
            M-->>GH: result and log
        end
        GH-->>Dev: results on the commit and in its pull request
    end
    Dev->>GH: request for macOS on a branch
    GH->>M: plugin with Clang
    M-->>GH: result and log
```
