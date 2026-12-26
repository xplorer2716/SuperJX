# PLAN-STA-001: Standalone requirements

## Overview
Writing of the requirements for the use of SuperJX without a host, from the behaviour of the Xplorer editor. By decision
of the owner, the implementation is not planned yet: it needs an ADR and tasks of its own.

## References
- **Requirements**: RQ-STA-001 to RQ-STA-015, RQ-STA-020, RQ-MID-008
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

### TASK-STA-005: Align the controller input with Xplorer
- **Tier**: M
- **Status**: Done
- **Description**: One port allowed for both inputs, all system messages other than SysEx sent, and the SysEx parameter messages of the controller applied and sent. No code.
- **Requirement refs**: RQ-STA-002, RQ-STA-011, RQ-STA-020, RQ-MID-008
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given the way Xplorer handles its inputs, When FTR-STA-001 is read, Then the shared port and the system messages follow it, and the difference for SysEx is explained.
  - Given the facts cited, When they are searched, Then all of them exist.
- **Dependencies**: TASK-STA-001
- **Assignee**: AI
- **Verification**: Xplorer code read with tree-sitter: the handlers of both inputs and the opening of the ports. The facts cited were all found in the index. JUCE, read only: on Windows, its classic MIDI layer shares one open device between two inputs (`juce_Midi_windows.cpp`, `InputDevice::open`); not tried. The index gives no duplicate identifier.
- **Assumptions**: On a shared port, an IPR or APR message is treated as one of the controller, since its origin is unknown. Only the control channel is accepted, as in RQ-MID-007. The A+B link does not apply. That a Novation Remote sends notes and SysEx is said by the owner, not checked.
