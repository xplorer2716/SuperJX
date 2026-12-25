# PLAN-CIN-001: Continuous integration

## Overview
Automatic configuration, build and tests on GitHub, as FTR-CIN-001 asks.

A first version of the workflow, with a test-report script and its tests, was drafted before this specification, against the
order of the process. It was set aside, uncommitted, and the requirements were written again without it: checks of forks, a
script for the test reports and files of test logs were removed, since no need asked for them. The implementation starts
only once the owner has read this specification.

## References
- **Requirements**: RQ-CIN-001 to RQ-CIN-007
- **ADRs**: ADR-CIN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-CIN-001: Write the integration workflow
- **Tier**: L
- **Status**: Not Started
- **Description**: `.github/workflows/ci.yml` and its use in `CONTRIBUTING.md`. The Linux packages are those that the build reads: a trial showed that `libxi-dev`, missing from the list of Xplorer, is one of them.
- **Requirement refs**: RQ-CIN-001 to RQ-CIN-007
- **ADR refs**: ADR-CIN-001 (DEC-CIN-001 to DEC-CIN-009)
- **Acceptance Criteria**:
  - Given the workflow file, When `actionlint` and ShellCheck read it, Then there is no finding.
  - Given the conditions of the file, When they are evaluated for a push to a session branch, to `dev`, to `main` and for a request, Then the systems are those of the requirements.
  - Given the commands of the Linux job, When they are run on a Linux computer, Then they succeed, and they fail with a skipped test.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Not started
- **Assumptions**: `dev` stays the default branch; the account has GitHub Free or Pro

### TASK-CIN-002: Check the workflow on GitHub
- **Tier**: M
- **Status**: Not Started
- **Description**: Follow the first runs, correct what MSVC and Clang refuse, and replace the assumed times of ADR-CIN-001 by the real ones. No system but Linux can be tried before.
- **Requirement refs**: RQ-CIN-001 to RQ-CIN-006
- **ADR refs**: ADR-CIN-001
- **Acceptance Criteria**:
  - Given a push to a session branch, When its check ends, Then Linux and Windows succeed and macOS did not run.
  - Given the pull request of this branch, When it is opened, Then it shows these results without a second check.
  - Given two pushes in a row, When the second check starts, Then the first one is cancelled.
  - Given a push that only changes `docs/`, When it is received, Then no check runs.
  - Given the merge into `dev`, When its check ends, Then macOS succeeds, and a request on a branch checks macOS alone.
- **Dependencies**: TASK-CIN-001
- **Assignee**: AI
- **Verification**: Not started
- **Assumptions**: The corrections of the source code, if any, get their own task when they are larger than Tier S
