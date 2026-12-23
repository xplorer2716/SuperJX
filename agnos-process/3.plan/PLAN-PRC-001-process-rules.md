# PLAN-PRC-001: Project process rules

## Overview
Rules added to `agnos-process/project-rules.md` after the session of 2026-12-23, chosen by the owner from its friction
counters (`METRICS_LOG.md`: 4 recoveries, 7 discrepancies found by verification).

## References
- **Requirements**: RQ-BLD-001, RQ-SYX-010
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
