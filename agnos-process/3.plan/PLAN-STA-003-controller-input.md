# PLAN-STA-003: Controller input

## Overview
Third port of the standalone application, for playing the JX-10 and changing its sound from a keyboard, a controller or a DAW, with its
settings kept and their window. Everything is tested with simulated ports, without a JX-10: the points marked **Hardware** in
FTR-STA-001 stay open at its end. The owner asked on 2026-12-26 for the decisions, the plan and the implementation without
intermediate approval, checked by a verification agent.

RQ-STA-014 is not planned: its third line and its brighter light must first be designed with the owner.

## References
- **Requirements**: RQ-STA-001 to RQ-STA-013, RQ-STA-015, RQ-STA-016, RQ-STA-018, RQ-STA-020, RQ-STA-021, RQ-GUI-021
- **ADRs**: ADR-STA-002, ADR-STA-001, ADR-MID-001, ADR-DAW-001, ADR-DSN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-STA-008: Send the played messages
- **Tier**: L
- **Status**: Done
- **Description**: Controller input in the session, line of played messages sent before the queue, playing channel, program changes, system messages and release of the held notes.
- **Requirement refs**: RQ-STA-001, RQ-STA-005, RQ-STA-006, RQ-STA-011, RQ-STA-012, RQ-STA-015
- **ADR refs**: ADR-STA-002 (DEC-STA-007, DEC-STA-008, DEC-STA-011, DEC-STA-015)
- **Acceptance Criteria**: those of RQ-STA-005, RQ-STA-006, RQ-STA-011, RQ-STA-012 and RQ-STA-015; those of RQ-STA-001 on the ports
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: `plugin` 335 of 335, clean copy of `core` 195 of 195, none skipped. The new tests did not compile before the code. Rules of the messages, with a chosen clock: `PlayedMessagesTests.cpp`; simulated ports and the real sending thread, 1000 notes in 5 ms at P99 while 100 changes wait included: `ControllerPortTests.cpp`. Not tried: real ports, a JX-10, Windows, macOS.
- **Assumptions**: The end of the session releases the notes in the destructor, for at most 100 ms. The program number shown for the Patch is not changed by a program change, since no document says how the JX-10 numbers it.

### TASK-STA-009: Apply the SysEx and NRPN of the controller
- **Tier**: L
- **Status**: Done
- **Description**: IPR, APR and NRPN messages of the controller input applied as changes and sent with the chosen transport, with the reader of TASK-MID-013.
- **Requirement refs**: RQ-STA-020, RQ-STA-021, RQ-GUI-021
- **ADR refs**: ADR-STA-002 (DEC-STA-009, DEC-STA-010)
- **Acceptance Criteria**: those of RQ-STA-020 and RQ-STA-021, and those of RQ-GUI-021 for the controller
- **Dependencies**: TASK-STA-008, TASK-MID-012, TASK-MID-013
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: 0 tests failed out of 337 in `plugin`, 0 tests failed out of 197 in the clean copy of `core`, none skipped. The new tests did not compile before the code. `ControllerChangesTests.cpp` checks each criterion; the warning with NRPN: `SessionRelayTests.cpp`. Not tried with a real controller.
- **Assumptions**: A change is kept and shown without an output too, as one of the user. The last changes of a controller that is closed before the message thread reads them are lost.

### TASK-STA-010: Assign controllers to parameters
- **Tier**: L
- **Status**: Done
- **Description**: List of choices shared with the host parameters, table of assignments in the session, conversion of the values, and controllers ignored while the pointer holds their parameter.
- **Requirement refs**: RQ-STA-007, RQ-STA-008, RQ-STA-009, RQ-STA-010
- **ADR refs**: ADR-STA-002 (DEC-STA-010, DEC-STA-012)
- **Acceptance Criteria**: those of RQ-STA-007, RQ-STA-008 and RQ-STA-010; those of RQ-STA-009 without the window
- **Dependencies**: TASK-STA-008
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: `plugin` 342 of 342, clean copy of `core` 201 of 201, none skipped. The new tests did not compile before the code. `SoundChoicesTests.cpp`, `ControllerAssignmentTests.cpp`; slider held by the pointer: `ToneColumnTests.cpp`. The recorded list of the host parameters did not change. ThreadSanitizer: no data race in the tests of `editor` and `midi`, built apart.
- **Assumptions**: A held parameter is that of a slider: a key acts at once. The alpha dial holds nothing. A slider that is greyed or whose window goes is released.

### TASK-STA-011: Keep the controller settings
- **Tier**: L
- **Status**: Done
- **Description**: Controller settings in the relay, with the refusal of a port already used by the other input, the report of a failure, and their optional part in the settings file.
- **Requirement refs**: RQ-STA-001, RQ-STA-002, RQ-STA-003, RQ-STA-004, RQ-STA-009, RQ-STA-018
- **ADR refs**: ADR-STA-002 (DEC-STA-013), ADR-STA-001 (DEC-STA-004, DEC-STA-005)
- **Acceptance Criteria**: those of RQ-STA-002, and those of RQ-STA-003, RQ-STA-004 and RQ-STA-018 for these settings
- **Dependencies**: TASK-STA-010
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: 0 tests failed out of 347 in `plugin`, 0 tests failed out of 201 in the clean copy of `core`, none skipped. The new tests did not compile before the code. Relay: `ControllerSettingsTests.cpp`; file and menus: `SettingsTests.cpp`. Nothing of the controller is in the text of a project.
- **Assumptions**: A port that has failed is opened again when the same settings are accepted. Settings that are all initial are not written.

### TASK-STA-012: Build the MIDI settings window
- **Tier**: L
- **Status**: Done
- **Description**: Window with a copy of the settings and the controller table, opened by the menu MIDI, applied when it is accepted.
- **Requirement refs**: RQ-STA-001, RQ-STA-002, RQ-STA-009, RQ-STA-013, RQ-STA-016
- **ADR refs**: ADR-STA-002 (DEC-STA-014), ADR-STA-001 (DEC-STA-002, DEC-STA-005), ADR-DSN-001
- **Acceptance Criteria**: those of RQ-STA-013 and RQ-STA-009, and those of RQ-STA-001 and RQ-STA-002 on the acceptance
- **Dependencies**: TASK-STA-011
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: `plugin` 351 of 351, clean copy of `core` 201 of 201, none skipped; the first commit of this task had left one failure, a raw visual value refused by RQ-DSN-010, corrected by the next one. The new tests did not compile before the code. `SettingsViewTests.cpp` checks each criterion, `MainMenuTests.cpp` the entry of the menu. Real program: the menu opens the window, whose capture was read. Not tried: Windows, macOS, real ports.
- **Assumptions**: The option of the held notes is a list Yes or No, as the other settings. The window has a fixed size. After a failure of the controller input, it stays open.

### TASK-STA-013: Correct the defects found by the verification
- **Tier**: L
- **Status**: Done
- **Description**: Defects of the controller input found by the verification agent on 2026-12-26: number of an IPR message that the sound does not have, port found by its name and then forgotten, change that waits for another one to leave, "all notes off" for an input that never opened. Tests of the criteria that had none.
- **Requirement refs**: RQ-STA-001, RQ-STA-003, RQ-STA-007, RQ-STA-012, RQ-STA-013, RQ-STA-018, RQ-STA-020, RQ-STA-021, RQ-GUI-021
- **ADR refs**: ADR-STA-002 (DEC-STA-008, DEC-STA-013), ADR-STA-001 (DEC-STA-005)
- **Acceptance Criteria**:
  - Given an IPR message of the controller whose number the sound does not have, When it arrives, Then nothing changes and nothing leaves for it.
  - Given a controller port found by its name, When the settings are accepted as they are, Then it stays open.
  - Given a sending thread that sleeps, When a change of the controller is applied, Then it leaves without waiting for anything else.
  - Given a controller port that refuses to open, When it is chosen, Then nothing is sent.
- **Dependencies**: TASK-STA-012
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: `plugin` 356 of 356, clean copy of `core` 204 of 204, none skipped. The tests were committed first (`c466745`): four scenarios failed for the four defects, and pass now. New tests for the criteria that the verification found without any: warning after a real message of the controller, no flashing, sources of the application apart from those of the plugin (`StandaloneSourcesTests.cpp`).
- **Assumptions**: In the six earlier tasks of 2026-12-26, tests and code share one commit: the history does not prove that the tests came first.
