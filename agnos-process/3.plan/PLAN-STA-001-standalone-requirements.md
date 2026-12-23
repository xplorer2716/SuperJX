# PLAN-STA-001: Standalone requirements

## Overview
Writing of the requirements for the use of SuperJX without a host, from the behaviour of the Xplorer editor. By decision
of the owner, the implementation is not planned yet: it needs an ADR and tasks of its own.

## References
- **Requirements**: RQ-STA-001 to RQ-STA-015
- **ADRs**: None

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-STA-001: Write the standalone requirements
- **Tier**: M
- **Status**: Done
- **Description**: Feature file for the ports of the standalone application, its controller input, the assignment of controllers to parameters and the saved settings. No code.
- **Requirement refs**: RQ-STA-001 to RQ-STA-015
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given the way Xplorer handles its three ports, When FTR-STA-001 is read, Then each behaviour is required, or its difference is explained.
  - Given the facts cited in FTR-STA-001, When they are searched, Then all of them exist.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: The Xplorer facts were read in its code, its requirements and its manual, and the JX-10 facts in the Vecoven manual. The index gives 15 requirements without a duplicate identifier. Approved by the owner on 2026-12-23.
- **Assumptions**: The limit of 5 ms of RQ-STA-015 is a choice of this project. The points marked "Hardware" are to be validated on a JX-10.
