# PLAN-PRC-001: Project process rules

## Overview
Rules added to `agnos-process/project-rules.md` after the session of 2026-12-23, chosen by the owner from its friction
counters (`METRICS_LOG.md`: 4 recoveries, 7 discrepancies found by verification).

## References
- **Requirements**: RQ-BLD-001, RQ-BLD-005, RQ-SYX-010, RQ-DSN-010
- **ADRs**: None

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-PRC-001: Add verification and environment rules
- **Tier**: M
- **Status**: Done
- **Description**: Three rules: test on a clean copy, comparison of the requirements with the real files, known traps of the Windows environment.
- **Requirement refs**: RQ-BLD-001, RQ-SYX-010
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given the staged files, When the command of the first rule is run, Then the clean copy builds and its tests pass.
  - Given the project rules, When their size is measured, Then they stay within their budget and contradict no other rule.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Staged files exported with git checkout-index to an empty folder: core preset built, 21 tests of 21 passed, 0 skipped, in 73 s. Budget: target=agnos-process/project-rules.md ceiling=100 lines=41 left=59. Read again against the other rules: no contradiction; the Git Bash rule applies only when that shell is used.
- **Assumptions**: The three themes were approved together, so they form a single iteration. No automated test: only documents change

### TASK-PRC-002: Add compilation trap rules
- **Tier**: S
- **Status**: Done
- **Description**: Traps of C++ and JUCE met in session EDT, moved from its checkpoint to the project rules; chosen by the owner on 2026-12-24 (4 of the 6 error recoveries of that session).
- **Requirement refs**: RQ-BLD-005, RQ-DSN-010
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given the project rules, When their size is measured, Then they stay within their budget of 100 lines.
- **Dependencies**: TASK-PRC-001
- **Assignee**: AI
- **Verification**: N/A (Tier S)
- **Assumptions**: None

### TASK-PRC-003: Add rules for delegated work
- **Tier**: M
- **Status**: Done
- **Description**: The owner asked on 2026-12-25 that agents follow the process: the one of the continuous integration, given the specification and the implementation in one request, wrote the workflow first, then the requirements and the decision, without any plan.
- **Requirement refs**: RQ-BLD-003
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given the project rules, When their size is measured, Then they stay within their budget of 100 lines.
  - Given a request to an agent, When it is compared with the rules, Then it holds one stage only, and an implementation names the commit of its specification.
- **Dependencies**: TASK-PRC-002
- **Assignee**: AI
- **Verification**: 60 lines of 100. The agent of the continuous integration was stopped before any commit and brought back to the specification alone. Not seen yet: an implementation request under these rules.
- **Assumptions**: The commits of an agent separate specification, tests and code, since the dates of files do not survive a merge.

### TASK-PRC-004: Add GCC compilation trap rules
- **Tier**: S
- **Status**: Done
- **Description**: Traps of GCC met in the third session EDT, on Linux; chosen by the owner on 2026-12-25 among two themes (counter: 9 error recoveries, about 5 of them from the build with GCC).
- **Requirement refs**: RQ-BLD-005
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given the project rules, When their size is measured, Then they stay within their budget of 100 lines.
- **Dependencies**: TASK-PRC-002
- **Assignee**: AI
- **Verification**: `target=agnos-process/project-rules.md ceiling=100 lines=64 left=36`
- **Assumptions**: The two errors of the linker are not listed: `CMakeLists.txt` already prevents them.

### TASK-PRC-005: Add the verification rule in shorter rules
- **Tier**: M
- **Status**: Done
- **Description**: Verification by another agent before a merge, chosen by the owner on 2026-12-26 among three themes (counter: 24 discrepancies found by verification in the session CTR), and all the rules made shorter, as the owner asked.
- **Requirement refs**: RQ-BLD-001
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given the project rules, When their size is measured, Then they stay within their budget of 100 lines.
  - Given the earlier rules, When the new text is compared with them, Then each one is still there.
- **Dependencies**: TASK-PRC-004
- **Assignee**: AI
- **Verification**: `target=agnos-process/project-rules.md ceiling=100 lines=59 left=41`. Compared rule by rule with the earlier text by another agent, whose seven findings, none blocking, are corrected.
- **Assumptions**: The verification also covers the specification, as in the session CTR.

### TASK-PRC-006: Require a new folder for each clean copy
- **Tier**: S
- **Status**: Done
- **Description**: The clean copy rule asks for a new folder each time, without a change in it. In TASK-PRM-003, a file exchanged in a copy already built left an outdated test program, and three false failures.
- **Requirement refs**: RQ-BLD-001
- **ADR refs**: None
- **Acceptance Criteria**: Given the project rules, When a clean copy is made, Then they ask for a new folder.
- **Dependencies**: TASK-PRC-001
- **Assignee**: AI
- **Verification**: N/A (Tier S)
- **Assumptions**: None

### TASK-PRC-007: Add the traps of the session SYC
- **Tier**: S
- **Status**: Done
- **Description**: Names of constants already used by the tests, encoding and line ends of the scripts on Windows, place of the sources of JUCE: chosen by the owner on 2026-12-28 among three themes (counters: 5 recoveries, 6 discrepancies).
- **Requirement refs**: RQ-BLD-001, RQ-BLD-005
- **ADR refs**: None
- **Acceptance Criteria**: Given the project rules, When their size is measured, Then they stay within their budget of 100 lines.
- **Dependencies**: TASK-PRC-006
- **Assignee**: AI
- **Verification**: 62 lines. With `PYTHONUTF8=1`, `draw_views.py` writes « » as in the committed picture.
- **Assumptions**: None

### TASK-PRC-008: Require a result read before its announcement
- **Tier**: S
- **Status**: Done
- **Description**: Tests of TASK-SYC-009 were announced as passing while two failed: rule chosen by the owner on 2026-12-30 (counters: 3 recoveries, 4 discrepancies).
- **Requirement refs**: RQ-BLD-001
- **ADR refs**: None
- **Acceptance Criteria**: Given the project rules, When their size is measured, Then they stay within their budget of 100 lines.
- **Dependencies**: TASK-PRC-007
- **Assignee**: AI
- **Verification**: 64 lines.
- **Assumptions**: None
