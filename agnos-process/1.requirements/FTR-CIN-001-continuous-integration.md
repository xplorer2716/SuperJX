# FTR-CIN-001: Continuous integration

## Overview
Configuration, build and tests of SuperJX on computers of GitHub at each change, asked by the owner on 2026-12-25. It fills
a gap: the code written in cloud sessions is built with GCC on Linux only (TASK-BLD-003), never with MSVC. The owner chose on
2026-12-25 that Windows alone is checked automatically for now; Linux and macOS are ready, and checked by hand only
(RQ-CIN-002).

Out of scope: packaging, signature, publication, version numbers; checks of pull requests from forks, since the repository
is private.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: Developers and AI agents

---

## Functional Requirements

### RQ-CIN-001: Build check at each push
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN commits that change a file read by the build or by the tests are pushed to a branch, the continuous integration SHALL configure, build and test SuperJX once on Windows with MSVC.
- **Rationale**: Windows is a target (RQ-BLD-002) that cloud sessions cannot build; they check Linux themselves (skill `linux-checks`). `CONTRIBUTING.md` asks for a successful check before a merge.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a session branch, When a commit that changes a source file is pushed, Then the commit has one result, for Windows.
  - Given a branch with an open pull request, When a commit is pushed to it, Then the checks run once and the pull request shows their results.
  - Given source code with a warning of MSVC, When it is pushed, Then the result is a failure.
  - Given a push that only changes documentation that no test reads, When it is received, Then no check runs.
- **Dependencies**: RQ-BLD-001, RQ-BLD-002, RQ-BLD-003, RQ-BLD-005

### RQ-CIN-002: Build check on Linux and macOS by hand
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a developer asks for the check of a branch on Linux or on macOS, the continuous integration SHALL configure, build and test SuperJX on this system only.
- **Rationale**: Both are targets (RQ-BLD-002), and macOS was never built. The owner chose on 2026-12-25 to keep them in the continuous integration without any automatic start. A minute costs 0.006 USD on Linux and 0.062 USD on macOS (RQ-CIN-006).
- **Priority**: Should
- **Acceptance Criteria**:
  - Given any branch, `dev` and `main` included, When a commit is pushed to it, Then nothing runs on Linux nor on macOS.
  - Given a branch, When a developer asks for macOS, Then macOS alone is checked.
  - Given the check of Linux in progress on a branch, When a developer asks for macOS on it, Then both checks go to their end.
- **Dependencies**: RQ-CIN-001

### RQ-CIN-003: Cancellation of outdated checks
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a push starts a check of a branch whose previous push is still being checked, the continuous integration SHALL cancel the previous check.
- **Rationale**: Sessions push often; the minutes of a replaced commit would be paid for nothing (RQ-CIN-006).
- **Priority**: Should
- **Acceptance Criteria**: Given a check in progress on a branch, When a second push starts one, Then the first one is cancelled and those of the other branches go on.
- **Dependencies**: RQ-CIN-001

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

---

## Non-Functional Requirements

### RQ-CIN-006: Highest price of a check
- **Category**: Non-Functional
- **NFR Type**: Scalability
- **EARS Type**: Ubiquitous
- **Statement**: The check of a commit SHALL cost at most 0.40 USD on Windows, 0.24 USD on Linux and 2.48 USD on macOS, whatever happens in it.
- **Metric**: Longest permitted time multiplied by the price per minute of the system: 40 x 0.010 = 0.40; 40 x 0.006 = 0.24; 40 x 0.062 = 2.48
- **Measurement Method**: Time limits of the workflow and prices of GitHub. On 2026-12-25, a private repository draws on a monthly amount of money, 12 USD with GitHub Free or 18 USD with GitHub Pro; the minutes with multipliers no longer exist. Prices per minute: Linux 0.006, Windows 0.010, macOS 0.062 USD, each job rounded up to the minute. Sources: <https://docs.github.com/en/billing/concepts/product-billing/github-actions>, <https://docs.github.com/en/billing/reference/actions-runner-pricing>
- **Priority**: Must
- **Acceptance Criteria**: Given a blocked build, When 40 minutes have passed, Then it is stopped and its result is a failure.
- **Dependencies**: RQ-CIN-001, RQ-CIN-002, RQ-CIN-003

### RQ-CIN-007: Rights of the checks
- **Category**: Non-Functional
- **NFR Type**: Security
- **EARS Type**: Ubiquitous
- **Statement**: The continuous integration SHALL have no other right than reading the source code, and SHALL fix third-party actions to an exact revision.
- **Metric**: 0 right to write, 0 secret, 100 % of the actions given by the full hash of a commit
- **Measurement Method**: Reading of the workflow file
- **Priority**: Must
- **Acceptance Criteria**: Given an action whose tag was moved to other code, When a check runs, Then the code used is still the one that was chosen.
- **Dependencies**: None
