# PLAN-CIN-001: Continuous integration

## Overview
Automatic configuration, build and tests on GitHub, as FTR-CIN-001 asks.

A first version of the workflow, with a test-report script and its tests, was drafted before this specification, against the
order of the process. It was set aside, uncommitted, and the requirements were written again without it: checks of forks, a
script for the test reports and files of test logs were removed, since no need asked for them. The owner
read this specification on 2026-12-25 and reduced it to Windows for now.

## References
- **Requirements**: RQ-CIN-001, RQ-CIN-003 to RQ-CIN-007; RQ-CIN-002 is deferred, without task
- **ADRs**: ADR-CIN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-CIN-001: Write the integration workflow
- **Tier**: L
- **Status**: Not Started
- **Description**: `.github/workflows/ci.yml` and its use in `CONTRIBUTING.md`.
- **Requirement refs**: RQ-CIN-001, RQ-CIN-003 to RQ-CIN-007
- **ADR refs**: ADR-CIN-001 (DEC-CIN-001 to DEC-CIN-009)
- **Acceptance Criteria**:
  - Given the workflow file, When `actionlint` and ShellCheck read it, Then there is no finding.
  - Given the conditions of the file, When they are evaluated for a push to a session branch, to `dev` and to `main`, and for the opening of a pull request, Then each push starts the Windows job once and the opening starts nothing.
  - Given the check of the test report, When it reads reports with no, one skipped and one disabled test, Then it accepts the first and refuses the two others.
  - Given a list of changed files, When it is compared with the ignored paths, Then no file read by the build or the tests is ignored.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Not started
- **Assumptions**: `dev` stays the default branch; the account is GitHub Free

### TASK-CIN-002: Check the workflow on GitHub
- **Tier**: M
- **Status**: Not Started
- **Description**: Follow the first runs, correct what MSVC refuses, and replace the assumed time of ADR-CIN-001 by the real one. Nothing can be tried on Windows before.
- **Requirement refs**: RQ-CIN-001, RQ-CIN-003 to RQ-CIN-006
- **ADR refs**: ADR-CIN-001
- **Acceptance Criteria**:
  - Given a push to a session branch, When its check ends, Then Windows succeeds and nothing else ran.
  - Given the pull request of this branch, When it is opened, Then it shows this result without a second check.
  - Given two pushes in a row, When the second check starts, Then the first one is cancelled.
  - Given a push that only changes `docs/`, When it is received, Then no check runs.
- **Dependencies**: TASK-CIN-001
- **Assignee**: AI
- **Verification**: Not started
- **Assumptions**: The corrections of the source code, if any, get their own task when they are larger than Tier S
