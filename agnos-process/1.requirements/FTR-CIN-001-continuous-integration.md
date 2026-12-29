# FTR-CIN-001: Continuous integration

## Overview
Configuration, build and tests of SuperJX on computers of GitHub at each change, asked by the owner on 2026-12-25, then
delivery of the program by the same system as Xplorer, asked on 2026-12-28. The owner then chose the 15 workflows of Xplorer
in place of the single check on Windows, knowing their price for a private repository (RQ-CIN-006).

| Stream | Started by | Systems and configurations | Published |
|---|---|---|---|
| canary | push to a branch other than `dev` and `main` | Windows x64, macOS arm64, Linux x64; Debug and Release | nothing: files kept with the run |
| preprod | push to `dev`, or pull request to `dev` | the same six | pre-release, for the push only |
| prod | tag set by `cut-deployment` on `main` | the same systems, Release only | release |

Out of scope: paid signature of the programs, installers, checks of pull requests from forks, since the repository is private.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: Developers and AI agents

---

## Functional Requirements

### RQ-CIN-001: Build check at each push
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN commits that change a file read by the build or by the tests are pushed to a branch other than `main`, or to a pull request to `dev`, the continuous integration SHALL configure, build and test SuperJX on Windows, macOS and Linux, in Debug and in Release.
- **Rationale**: Amended on 2026-12-28: the owner chose the matrix of Xplorer (FACT-XPR-019, FACT-XPR-027), instead of Windows alone. A pull request is built as it would be once merged. `CONTRIBUTING.md` asks for a successful check before a merge.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a feature branch without a pull request, When a commit that changes a source file is pushed, Then it has six results, whose names give the system, the architecture, the configuration and the stream.
  - Given a pull request to `dev`, When a commit is pushed to its branch, Then six more results check the merged code.
  - Given a check on a feature branch, When it succeeds, Then its programs can be downloaded from the run.
  - Given source code with a warning of one of the three compilers, When it is pushed, Then its results are failures.
  - Given a push that only changes documentation that no test reads, When it is received, Then no check runs.
- **Dependencies**: RQ-BLD-001, RQ-BLD-002, RQ-BLD-003, RQ-BLD-005

### RQ-CIN-002: Check of the lower layers by hand
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a developer asks for the check of the lower layers of a branch, the continuous integration SHALL configure, build and test them on Linux without any graphic package.
- **Rationale**: Amended on 2026-12-28: the check of Linux and macOS is now automatic (RQ-CIN-001). What stays by hand is the proof of RQ-BLD-003, as the workflow `linux-headless-release` of Xplorer.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given any branch, When this check is asked, Then only the layers below the user interface are built, before any package is installed.
  - Given a push, When it is received, Then this check does not run.
- **Dependencies**: RQ-CIN-001, RQ-BLD-003

### RQ-CIN-003: Cancellation of outdated checks
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a push starts a check of a feature branch or of a pull request whose previous push is still being checked, the continuous integration SHALL cancel the previous check, and SHALL never cancel a publication.
- **Rationale**: Sessions push often; the minutes of a replaced commit would be paid for nothing (RQ-CIN-006). Xplorer does not cancel. Amended on 2026-12-28: a publication cut in its middle would leave a release without all its archives.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given a check in progress on a feature branch, When a second push starts one, Then the first one is cancelled and those of the other branches go on.
  - Given a publication in progress on `dev`, When a second push arrives, Then both pre-releases are complete.
- **Dependencies**: RQ-CIN-001, RQ-CIN-008

### RQ-CIN-004: Refusal of skipped tests
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a test is failed, skipped, disabled or not run, THEN the continuous integration SHALL report a failure.
- **Rationale**: Rule of the process: a skipped test is not a passed test. CTest 3.28 was seen to succeed with one skipped and one disabled test. No test is skipped today.
- **Priority**: Should
- **Acceptance Criteria**: Given a test that is skipped, When the tests run, Then the result is a failure.
- **Dependencies**: RQ-BLD-003

### RQ-CIN-005: Failure details in the check log
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a check fails, the continuous integration SHALL show in its log the messages of the compiler or the output of the failed tests.
- **Rationale**: The failure is corrected by someone who does not have the system concerned.
- **Priority**: Must
- **Acceptance Criteria**: Given a failed test on Windows, When the log of the check is read, Then it gives the name of the test, the failed condition and its values.
- **Dependencies**: RQ-CIN-001

### RQ-CIN-008: Pre-release at each change of dev
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN commits that change a file read by the build or by the tests are pushed to `dev`, the continuous integration SHALL publish one GitHub pre-release of this commit, with the archives of the three systems in Debug and in Release.
- **Rationale**: Stream "preprod" of Xplorer (FACT-XPR-019, FACT-XPR-020). Debug programs show the failed assertions to a tester. Each workflow adds its archive to the same release, whichever comes first.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a pull request merged into `dev`, When the six workflows end, Then one pre-release holds six archives, its tag is the full version and designates this commit, and it is not marked as the latest release.
  - Given an open pull request to `dev`, When it is built, Then nothing is published.
  - Given a failed test, When the workflow ends, Then its archive is not published.
  - Given a workflow run again, When it ends, Then its archive is replaced and no second release exists.
- **Dependencies**: RQ-CIN-001, RQ-CIN-004, RQ-CIN-010, RQ-BLD-009

### RQ-CIN-009: Production release from main on request
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the owner starts the workflow `cut-deployment` on `main`, the continuous integration SHALL tag the commit with its display version, then publish one GitHub release, marked as the latest, with the archives of the three systems in Release.
- **Rationale**: Same procedure as Xplorer (FACT-XPR-035, FACT-XPR-036): a merge into `main` publishes nothing, and nobody types a version. The merge is a new commit, so its version is not that of the tested pre-release: the notes name it.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a push to `main`, When it is received, Then nothing is built nor published.
  - Given `cut-deployment` started on `main`, When the three workflows end, Then the release holds three archives and its programs show a version without ending.
  - Given `cut-deployment` started on another branch, or on a commit already tagged, When it runs, Then it fails, gives the reason and creates no tag.
  - Given a tag pushed by hand that is not the version of its commit, When it is built, Then the workflow fails and publishes nothing.
  - Given the merge of `dev` into `main`, When the release is read, Then its notes name the pre-release that it promotes.
- **Dependencies**: RQ-CIN-010, RQ-CIN-011, RQ-BLD-009

### RQ-CIN-010: Content of a delivery archive
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: Each delivery archive SHALL be one `.zip` file named `SuperJX-<display version>-<system>-<architecture>-<configuration>.zip`, holding the VST3 plugin, the standalone program, the licence of SuperJX and its user manual in PDF.
- **Rationale**: Xplorer delivers one archive per system and configuration (FACT-XPR-024); SuperJX has the plugin in addition. The program of Linux is an AppImage, which starts without installing libraries (FACT-XPR-030).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given each archive, When it is opened, Then it holds `SuperJX.vst3`, `LICENSE`, `SuperJX-User-Manual.pdf` and `SuperJX.exe`, `SuperJX.app` or `SuperJX-<display version>-x86_64.AppImage`, and nothing else.
  - Given a missing part, When the archive is made, Then the workflow fails and names it.
  - Given the macOS archive, When it is extracted, Then both bundles start as they were built.
- **Dependencies**: RQ-BLD-002, RQ-BLD-009, RQ-BLD-012

### RQ-CIN-011: Notes of a release
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a release is created, the continuous integration SHALL write in its notes its stream, the commits since the previous release of the same stream, and how to install the plugin and start the unsigned program for the first time on each system.
- **Rationale**: The programs are not signed: each system warns or blocks at the first start, which looks like a fault (FACT-XPR-033, FACT-XPR-034). On macOS, the plugin is blocked too.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a release, When its notes are read, Then they hold the steps for Windows, macOS and Linux, for the program and for the plugin.
  - Given a production release that follows pre-releases, When its notes are read, Then the changes start at the previous production release.
  - Given a pre-release, When its notes are read, Then they say that it is not a production release.
- **Dependencies**: RQ-CIN-008, RQ-CIN-009

### RQ-CIN-012: Provenance of a published archive
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the repository is public, the continuous integration SHALL publish with each archive a signed attestation of the workflow and of the commit that built it.
- **Rationale**: As in Xplorer (FACT-XPR-039, FACT-XPR-040). GitHub offers attestations for a private repository only with GitHub Enterprise Cloud (to be confirmed in TASK-CIN-006): while SuperJX is private, the step is skipped, and starts by itself once the repository is public.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given the private repository, When an archive is published, Then the step is skipped and the workflow succeeds.
  - Given the public repository, When `gh attestation verify` reads a published archive, Then it succeeds.
- **Dependencies**: RQ-CIN-008, RQ-CIN-009

### RQ-CIN-013: Start check of the macOS program
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the Debug program of macOS is built for a feature branch, the continuous integration SHALL start it, check that it still runs after 5 seconds and keep a capture of the screen.
- **Rationale**: Nobody has a Mac here: a program can be built without a fault and stop at its start (FACT-XPR-043, FACT-XPR-044).
- **Priority**: Should
- **Acceptance Criteria**:
  - Given a program that stops at its start, When it is checked, Then the workflow fails.
  - Given a program that starts, When the workflow ends, Then the picture can be downloaded.
- **Dependencies**: RQ-CIN-001

### RQ-CIN-014: User manual beside the archives
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a pre-release or a release is published, the continuous integration SHALL add to it the PDF of the user manual, named `SuperJX-<display version>-User-Manual.pdf`, made from the same commit.
- **Rationale**: Asked by the owner on 2026-12-29. A musician can read it before downloading a program; the copy of each archive (RQ-CIN-010) goes with the program. A manual that cannot be made stops the publication, as any missing part.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a pre-release or a release, When its files are listed, Then it holds one PDF, whose cover has its version.
  - Given a manual that cannot be made, When the workflow runs, Then it fails and publishes no archive.
  - Given a change of the manual alone pushed to `dev`, When it is received, Then a pre-release is published.
- **Dependencies**: RQ-CIN-008, RQ-CIN-009, RQ-CIN-010, RQ-DOC-010

---

## Non-Functional Requirements

### RQ-CIN-006: Highest price of a check
- **Category**: Non-Functional
- **NFR Type**: Scalability
- **EARS Type**: Ubiquitous
- **Statement**: Each workflow SHALL cost at most 0.40 USD on Windows, 0.24 USD on Linux and 2.48 USD on macOS, whatever happens in it.
- **Rationale**: While the repository is private, its minutes are paid beyond the monthly amount of the account. Amended on 2026-12-28: a push now starts six workflows, or twelve with an open pull request; the owner accepted it.
- **Metric**: Longest permitted time multiplied by the price per minute of the system: 40 x 0.010 = 0.40; 40 x 0.006 = 0.24; 40 x 0.062 = 2.48
- **Measurement Method**: Time limits of the workflows and prices of GitHub, read on 2026-12-25: a private repository draws on 12 USD per month with GitHub Free or 18 USD with GitHub Pro. Sources: <https://docs.github.com/en/billing/concepts/product-billing/github-actions>, <https://docs.github.com/en/billing/reference/actions-runner-pricing>. Standard systems are free for a public repository
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a blocked build, When 40 minutes have passed, Then it is stopped and its result is a failure.
- **Dependencies**: RQ-CIN-001, RQ-CIN-003

### RQ-CIN-007: Rights of the workflows
- **Category**: Non-Functional
- **NFR Type**: Security
- **EARS Type**: Ubiquitous
- **Statement**: Each workflow SHALL have only the rights that its stream needs, and SHALL fix third-party actions to an exact revision.
- **Rationale**: Amended on 2026-12-28: publishing needs the right to write, which a check does not. Xplorer names its actions by a tag, which can be moved: this rule of SuperJX is kept.
- **Metric**: 0 right to write in the canary and by-hand checks; `contents`, `id-token` and `attestations` only in the publishing workflows; 1 secret, `CUT_DEPLOYMENT`, in `cut-deployment` only; 100 % of the actions of other repositories given by the full hash of a commit
- **Measurement Method**: Automated test that reads the workflow files
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an action whose tag was moved to other code, When a workflow runs, Then the code used is still the one that was chosen.
  - Given a canary workflow, When its rights are read, Then it can only read the source code.
  - Given a pull request, When it is built, Then no step that writes to the repository runs.
- **Dependencies**: RQ-CIN-008, RQ-CIN-009, RQ-CIN-012
