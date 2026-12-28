# PLAN-STA-001: Standalone requirements

## Overview
Writing of the requirements for the use of SuperJX without a host, from the behaviour of the Xplorer editor. By decision
of the owner, the implementation is not planned yet: it needs an ADR and tasks of its own.

## References
- **Requirements**: RQ-STA-001 to RQ-STA-015, RQ-STA-020, RQ-STA-021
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
- **Assumptions**: The shared port was a wrong reading of the request, corrected by TASK-STA-006. On a shared port, an IPR or APR message is treated as one of the controller, since its origin is unknown. Only the control channel is accepted, as in RQ-MID-007. The A+B link does not apply. That a Novation Remote sends notes and SysEx is said by the owner, not checked.

### TASK-STA-006: Restore the rejection of a shared port
- **Tier**: M
- **Status**: Done
- **Description**: The owner asked for notes and SysEx on the controller input, not for one port used by both inputs: RQ-STA-002 and RQ-MID-008 get back their text of before TASK-STA-005, and RQ-STA-020 names both kinds of messages. No code.
- **Requirement refs**: RQ-STA-002, RQ-STA-020, RQ-MID-008
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given RQ-STA-002 and RQ-MID-008, When they are compared with commit `f1dc729`, Then their text is the same.
  - Given RQ-STA-020, When it is read, Then a note and an IPR message of the same controller are both handled.
- **Dependencies**: TASK-STA-005
- **Assignee**: AI
- **Verification**: `git diff f1dc729`: no difference in FTR-MID-001 nor in RQ-STA-002. RQ-STA-020 has a criterion for a note followed by an IPR message.
- **Assumptions**: RQ-STA-011 keeps the text of TASK-STA-005: the owner asked for the behaviour of Xplorer.

### TASK-STA-007: Add the NRPN messages of the controller
- **Tier**: M
- **Status**: Done
- **Description**: The parameters that a controller sends as NRPN are applied and sent to the JX-10, instead of being treated as ordinary controllers. No code.
- **Requirement refs**: RQ-STA-005, RQ-STA-021
- **ADR refs**: None
- **Acceptance Criteria**:
  - Given RQ-STA-005 and RQ-STA-021, When they are read together, Then each controller follows one of them only.
  - Given the facts cited, When they are searched, Then all of them exist.
- **Dependencies**: TASK-STA-006
- **Assignee**: AI
- **Verification**: The numbers and the channel agree with RQ-MID-003. The facts cited were found in the index, which gives no duplicate identifier.
- **Assumptions**: The messages are also accepted when SysEx is chosen, then sent as SysEx, like RQ-STA-020 the other way round. Any channel is accepted, as for the notes and the assigned controllers.
