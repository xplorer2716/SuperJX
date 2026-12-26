# PLAN-MID-002: Transport choice with its warning

## Overview
One meaning for the choice between SysEx and NRPN, as decided with the owner on 2026-12-26: everything is accepted at the reception, the
choice decides the sending, and with NRPN no SysEx message leaves. What is not sent is shown to the user. A third choice, NRPN with
SysEx, was rejected: a JX-10 that accepts both gets everything with SysEx.

## References
- **Requirements**: RQ-MID-002, RQ-MID-004, RQ-MID-015, RQ-DAW-008, RQ-DAW-017, RQ-GUI-021, RQ-STA-020
- **ADRs**: ADR-MID-001, ADR-DAW-001, ADR-GUI-001, ADR-STA-002, ADR-DSN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-MID-011: Write the rules of the transport choice
- **Tier**: M
- **Status**: Done
- **Description**: Requirements for the meaning of the choice, the reception of NRPN, the end of the SysEx sending with NRPN and its warning. No code.
- **Requirement refs**: RQ-MID-002, RQ-MID-004, RQ-MID-015, RQ-DAW-008, RQ-DAW-017, RQ-GUI-021, RQ-STA-020
- **ADR refs**: ADR-MID-001 (DEC-MID-005)
- **Acceptance Criteria**:
  - Given the Vecoven manual, When RQ-MID-002 is read, Then it says that the JX-10 can accept SysEx, NRPN or both.
  - Given each origin of a change, When NRPN is chosen, Then a requirement says whether it is sent, and how the user is warned if not.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Menus read in the PDF of the manual, pages 43, 44, 64 and 67. The facts cited were found in the index, which gives no duplicate identifier.
- **Assumptions**: The place, the text and the end of the warning are a proposal: the owner asked for a warning only. The values of the menus 17 and 23 are not described by the manual.

### TASK-MID-012: Block SysEx sending with NRPN
- **Tier**: L
- **Status**: Done
- **Description**: A reloaded project and "Send sound" send nothing with NRPN, and the warning is shown on the main display and in the menu. The test that expects the three SysEx messages with NRPN changes with its requirement.
- **Requirement refs**: RQ-MID-004, RQ-DAW-008, RQ-DAW-017, RQ-GUI-021
- **ADR refs**: ADR-MID-001 (DEC-MID-005), ADR-DAW-001 (DEC-DAW-009), ADR-GUI-001 (DEC-GUI-007), ADR-DSN-001
- **Acceptance Criteria**: those of RQ-DAW-008, RQ-DAW-017 and RQ-GUI-021, except those of the controller input, which does not exist yet
- **Dependencies**: TASK-MID-011
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: all the tests of the `plugin` preset pass, clean copy of `core` 181 of 181, none skipped. The new tests did not compile before the code. Core: `WholeSoundTests.cpp`, `SessionCoreTests.cpp`; relay with a clock: `SessionRelayTests.cpp`; menu and display: `ConnectionPanelTests.cpp`, `DisplaysTests.cpp`. Six older scenarios expected SysEx to leave with NRPN: changed with RQ-MID-004 and RQ-DAW-008. Not seen in a real host.
- **Assumptions**: The mark is also set when the choice of NRPN removes what waited. A whole Tone that waited is not turned into NRPN changes.

### TASK-MID-013: Follow the NRPN changes of the JX-10
- **Tier**: M
- **Status**: Done
- **Description**: Reading of the NRPN changes of the Tone parameters on the synthesizer input, with their repetition ignored.
- **Requirement refs**: RQ-MID-015
- **ADR refs**: ADR-MID-001 (DEC-MID-006, DEC-MID-007), ADR-STA-002 (DEC-STA-009)
- **Acceptance Criteria**: those of RQ-MID-015
- **Dependencies**: TASK-MID-011
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: `plugin` 326 of 326, clean copy of `core` 186 of 186, none skipped. The new tests did not compile before the code. Reader: `NrpnReaderTests.cpp`; reception, with a step sent by IPR then NRPN as in FACT-HWT-008: `NrpnReceptionTests.cpp`.
- **Assumptions**: A number for both Tones, never seen from a JX-10, changes both. The repetition is recognised by the value alone.
