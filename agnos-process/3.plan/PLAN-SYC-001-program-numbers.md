# PLAN-SYC-001: Program number synchronisation

## Overview
Numbers of the Patch and of both Tones shown and chosen in the window, and followed in both directions. The specification comes from a trial on the JX-10
of the owner, made first. The owner gave the choices on 2026-12-28, then asked for the work to go on without waiting for an approval.

## References
- **Requirements**: RQ-SYC-001 to RQ-SYC-009
- **ADRs**: ADR-SYC-001, ADR-STA-002, ADR-MID-001, ADR-GUI-001, ADR-DSN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-SYC-001: Specify the program numbers
- **Tier**: M
- **Status**: Done
- **Description**: Trial of the program changes and of the Tone numbers on the JX-10, record of its results in the facts, then feature, decisions and plan, with the requirements that they change.
- **Requirement refs**: RQ-SYC-001 to RQ-SYC-006, RQ-IDX-001
- **ADR refs**: ADR-SYC-001
- **Acceptance Criteria**: Given the trial, When the facts are searched, Then its results are found and the specification cites them.
- **Dependencies**: None
- **Assignee**: AI, with the owner at the JX-10
- **Verification**: `build_facts.py`: 5 new facts, 1 changed, none retired. FACT-HWT-199 to FACT-HWT-203 are cited.
- **Assumptions**: The approval of the owner covers this plan. A cartridge is left out.

### TASK-SYC-002: Select programs from the session
- **Tier**: L
- **Status**: Done
- **Description**: The session selects a Patch or a Tone, keeps the numbers and the edit marks, and the relay keeps the choice of the confirmation with the MIDI settings.
- **Requirement refs**: RQ-SYC-002 to RQ-SYC-006
- **ADR refs**: ADR-SYC-001 (DEC-SYC-001, DEC-SYC-002, DEC-SYC-003, DEC-SYC-005)
- **Acceptance Criteria**: those of RQ-SYC-002 to RQ-SYC-006 on messages, numbers, edits and settings.
- **Dependencies**: TASK-SYC-001
- **Assignee**: AI
- **Verification**: `superjx_tests_editor`: 4 of the 5 scenarios of `ProgramSelectionTests.cpp` failed before the code; all 92 cases pass after it. `ctest` core: 211 of 211, also in a clean copy; plugin: 376 of 376; none skipped. Cppcheck not run: it is not installed on this computer.
- **Assumptions**: A key pressed again on its present value counts as an edit, since it is sent. The choice of the confirmation is not changed by the acceptance of the settings window, which does not show it.

### TASK-SYC-003: Show the program numbers
- **Tier**: L
- **Status**: Done
- **Description**: Numbers at the right of the names, lists that open at a click, question before a loss, entry in the menu Options; the two sliders of the Tone numbers leave the Patch area.
- **Requirement refs**: RQ-SYC-001 to RQ-SYC-006, RQ-GUI-007, RQ-GUI-008, RQ-STA-016, RQ-DSN-005, RQ-DSN-012
- **ADR refs**: ADR-SYC-001 (DEC-SYC-004), ADR-GUI-001, ADR-DSN-001
- **Acceptance Criteria**: those of RQ-SYC-001 to RQ-SYC-006 on the window, and those of RQ-GUI-007.
- **Dependencies**: TASK-SYC-002
- **Assignee**: AI
- **Verification**: `superjx_tests_ui`: 11 scenarios failed before the code; 121 of 121 pass after it. The expectations of four older test files follow RQ-GUI-007, RQ-GUI-008 and RQ-STA-016 as changed by TASK-SYC-001. Mockup drawn again and looked at; `check_document.py`: no fault. The picture of the README is still the earlier one: it is made on Linux.
- **Assumptions**: The Patches are listed by banks of 8 and the Tones by groups; the list may cover the dial while it is open.

### TASK-SYC-004: Try the numbers on the JX-10
- **Tier**: M
- **Status**: Done
- **Description**: The standalone program and the JX-10 of the owner, connected by the Babyface: choices in the window, then on the panel.
- **Requirement refs**: RQ-SYC-001 to RQ-SYC-005
- **ADR refs**: ADR-SYC-001
- **Acceptance Criteria**:
  - Given the standalone program connected, When a Patch then a Tone are chosen in the window, Then the window shows the names, numbers and values that the JX-10 sends.
  - Given a Patch chosen on the panel, When the window is read, Then it shows the number and the names of the JX-10.
- **Dependencies**: TASK-SYC-003
- **Assignee**: AI, with the owner for the panel
- **Verification**: 2026-12-28, standalone program and JX-10, SysEx: `--` at the start; Patch A2, then Tone 12 for A, shown with the names, numbers and values received; after an edit, the question comes, "Cancel" keeps all, "Load Patch A1" loads; without the confirmation, no question. NRPN: names greyed, Patch list open. Some answers of the JX-10 are cut before SuperJX (FACT-HWT-204); the same choice again repairs it. Patch A3 chosen on the panel by the owner: the owner reports that the window shows it.
- **Assumptions**: No automatic second request after a cut answer: it would load the sound again, which the owner has to decide.

### TASK-SYC-005: Ask again after a cut answer
- **Tier**: L
- **Status**: Done
- **Description**: The session sends the program change of a Patch chosen in the window a second time if its answer is cut.
- **Requirement refs**: RQ-SYC-007
- **ADR refs**: ADR-SYC-001 (DEC-SYC-006)
- **Acceptance Criteria**: those of RQ-SYC-007, then a trial of 100 choices on the JX-10.
- **Dependencies**: TASK-SYC-002
- **Assignee**: AI
- **Verification**: Both new scenarios failed before the code (5 assertions). `ctest` core 213 of 213, also in a clean copy; plugin 378 of 378; none skipped. JX-10, 2026-12-28: 100 choices then 71, none cut, none repeated; in a trial build that dropped one APR message in eight, 14 answers cut out of 41 choices, 14 second requests, no third one, all sounds whole before the next choice. Cppcheck not run: it is not installed on this computer.
- **Assumptions**: 500 ms, from the 360 ms measured at most. An answer of which nothing about the Patch arrives is not asked again.

### TASK-SYC-006: Correct the findings of the verification
- **Tier**: L
- **Status**: Done
- **Description**: Verification of the branch by an agent that wrote none of it: no blocking defect, two to correct, five minor. Edits made before the answer of the JX-10, Tone chosen on the panel, host changes not read yet, whole sound sent within the limit, window closed before the question, and the text of the requirements.
- **Requirement refs**: RQ-SYC-002, RQ-SYC-005, RQ-SYC-006, RQ-SYC-007, RQ-STA-003, RQ-DAW-007
- **ADR refs**: ADR-SYC-001 (DEC-SYC-003, DEC-SYC-004, DEC-SYC-006)
- **Acceptance Criteria**: those added to RQ-SYC-005 and RQ-SYC-007; and given a number picked, When the window closes before the question, Then nothing is shown nor sent.
- **Dependencies**: TASK-SYC-003, TASK-SYC-005
- **Assignee**: AI
- **Verification**: Before the code, 5 scenarios of the session failed, and closing the window between the pick and the question stopped the test program (access violation). `ctest` core 216 of 216, also in a clean copy; plugin 383 of 383; none skipped. Cppcheck 2.23: 0 critical, 13 wrong major findings, all in earlier code. JX-10: 8 choices shown whole. These corrections were not verified by another agent.
- **Assumptions**: The JX-10 sends the PGR message of a Tone chosen alone on the panel without its parent Patch; to be validated on the hardware. An action picked in a list while the host removes the whole plugin is not covered, as for the other menus.

### TASK-SYC-007: Close a name entry when its sound is replaced
- **Tier**: M
- **Status**: Done
- **Description**: Fault reported by the owner: a Tone name typed without the Enter key stayed on the display after another Patch was loaded, over the name received. The controls and the menus do not take the keyboard, so the entry stayed open.
- **Requirement refs**: RQ-GUI-011, RQ-GUI-008, RQ-SYC-004
- **ADR refs**: ADR-GUI-001 (DEC-GUI-006), ADR-SYC-001
- **Acceptance Criteria**: that added to RQ-GUI-011; and given a name entered with the Enter key, When another Patch is received, Then its names are shown.
- **Dependencies**: TASK-SYC-003
- **Assignee**: AI
- **Verification**: Before the code, the new scenario of the window failed for the three displays (9 assertions); that of the session already passed: with the Enter key, the name received was shown. After it, `ctest` core 217 of 217, also in a clean copy; plugin 385 of 385; none skipped. JX-10, 2026-12-28: the owner repeated the fault with the corrected program and reports that the name received is shown.
- **Assumptions**: The typed text is given up, as with Escape: it was meant for the earlier sound. A name alone received during the entry does not close it, as before.

### TASK-SYC-008: Add the Patch step keys
- **Tier**: M
- **Status**: Done
- **Description**: Group PATCH with the keys UP and DOWN at the top of the strip of commands. COPY and LINK go down to make room. New token `layout.stepOffset` 61; `layout.copyOffset` goes from 141 to 207 and `layout.linkOffset` from 291 to 353, the lines of the titles of the rows. Asked by the owner on 2026-12-29.
- **Requirement refs**: RQ-SYC-008, RQ-SYC-002, RQ-SYC-005, RQ-DSN-005, RQ-DSN-012
- **ADR refs**: ADR-SYC-001, ADR-DSN-001, ADR-GUI-001 (DEC-GUI-005)
- **Acceptance Criteria**: those of RQ-SYC-008.
- **Dependencies**: None
- **Assignee**: AI, except the trial on the JX-10 (owner)
- **Verification**: 2 tests seen failing before the code, then `plugin` 419 of 419 and clean copy of `core` 228 of 228, none skipped. `check_document.py`: no fault. Picture of the README made again and looked at: the three titles are on the lines of those of the rows. 2026-12-29: the owner reports the trial of the keys on the JX-10 correct.
- **Assumptions**: UP goes to the next number, as A1 to A2. A key that can do nothing is greyed, as the other unavailable keys. The picture of the README is made again.

### TASK-SYC-009: Load A1 once both ports are open
- **Tier**: M
- **Status**: Done
- **Description**: The relay chooses the Patch A1 when a choice of the user opens the second of both ports, if the number is not known and nothing is edited. Limits chosen by the owner on 2026-12-29.
- **Requirement refs**: RQ-SYC-009, RQ-SYC-002, RQ-SYC-005, RQ-DAW-010, RQ-STA-003
- **ADR refs**: ADR-SYC-001 (DEC-SYC-001), ADR-GUI-001
- **Acceptance Criteria**: those of RQ-SYC-009.
- **Dependencies**: TASK-SYC-008
- **Assignee**: AI, except the trial on the JX-10 (owner)
- **Verification**: 1 test seen failing before the code, then `plugin` 420 of 420 and clean copy of `core` 228 of 228, none skipped; 88 tests on ports and settings passed 8 times each. Three tests that accept both ports now expect A1, or restore the ports before. `check_document.py`: no fault. 2026-12-29: the owner reports the trial on the JX-10 correct.
- **Assumptions**: The confirmation turned off does not change the limits: an edited sound is never replaced by itself.

### TASK-SYC-010: Place the step keys side by side
- **Tier**: M
- **Status**: Done
- **Description**: DOWN on the left and UP on the right, on one line, with the arrow of the copy keys inside and the caption above. Asked by the owner on 2026-12-29.
- **Requirement refs**: RQ-SYC-008, RQ-DSN-005, RQ-DSN-012
- **ADR refs**: ADR-DSN-001
- **Acceptance Criteria**: that of RQ-SYC-008 on the drawing.
- **Dependencies**: TASK-SYC-008
- **Assignee**: AI
- **Verification**: 1 test seen failing before the code, then `plugin` 420 of 420 and clean copy of `core` 228 of 228, none skipped. `check_document.py`: no fault. Picture of the README made again and looked at: captions and keys are on the lines of those of the first row.
- **Assumptions**: Width of the on/off keys (`size.toggleWidth`), so that both fit in the strip, and height of the copy keys. Captions on the line of those of the first row.

### TASK-SYC-011: Offer the confirmation in the connection menu
- **Tier**: M
- **Status**: Done
- **Description**: Entry "Confirm the loss of edits" in the menu of the connection state, the same as in the lists of numbers and in the menu Options. Asked by the owner on 2026-12-30.
- **Requirement refs**: RQ-SYC-006, RQ-SYC-005, RQ-GUI-014
- **ADR refs**: ADR-SYC-001 (DEC-SYC-005), ADR-GUI-001 (DEC-GUI-005)
- **Acceptance Criteria**: those of RQ-SYC-006 on this menu.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: 3 tests seen failing before the code, 2 of them for the new entry in lists that they already read; then `plugin` 434 of 434, the test of the user manual not committed yet included, and clean copy of `core` 231 of 231, none skipped. `check_document.py`: no fault. The menu was not looked at on the screen.
- **Assumptions**: The entry is below the delay between messages, in both modes. The user manual, being read by the owner, is completed afterwards.
