# PLAN-SYC-001: Program number synchronisation

## Overview
Numbers of the Patch and of both Tones shown and chosen in the window, and followed in both directions. The specification comes from a trial on the JX-10
of the owner, made first. The owner gave the choices on 2026-12-28, then asked for the work to go on without waiting for an approval.

## References
- **Requirements**: RQ-SYC-001 to RQ-SYC-006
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
- **Status**: Not Started
- **Description**: The session selects a Patch or a Tone, keeps the numbers and the edit marks, and the relay keeps the choice of the confirmation with the MIDI settings.
- **Requirement refs**: RQ-SYC-002 to RQ-SYC-006
- **ADR refs**: ADR-SYC-001 (DEC-SYC-001, DEC-SYC-002, DEC-SYC-003, DEC-SYC-005)
- **Acceptance Criteria**: those of RQ-SYC-002 to RQ-SYC-006 on messages, numbers, edits and settings.
- **Dependencies**: TASK-SYC-001
- **Assignee**: AI
- **Verification**: 
- **Assumptions**: 

### TASK-SYC-003: Show the program numbers
- **Tier**: L
- **Status**: Not Started
- **Description**: Numbers at the right of the names, lists that open at a click, question before a loss, entry in the menu Options; the two sliders of the Tone numbers leave the Patch area.
- **Requirement refs**: RQ-SYC-001 to RQ-SYC-006, RQ-GUI-007, RQ-GUI-008, RQ-STA-016, RQ-DSN-005, RQ-DSN-012
- **ADR refs**: ADR-SYC-001 (DEC-SYC-004), ADR-GUI-001, ADR-DSN-001
- **Acceptance Criteria**: those of RQ-SYC-001 to RQ-SYC-006 on the window, and those of RQ-GUI-007.
- **Dependencies**: TASK-SYC-002
- **Assignee**: AI
- **Verification**: 
- **Assumptions**: 

### TASK-SYC-004: Try the numbers on the JX-10
- **Tier**: M
- **Status**: Not Started
- **Description**: The standalone program and the JX-10 of the owner, connected by the Babyface: choices in the window, then on the panel.
- **Requirement refs**: RQ-SYC-001 to RQ-SYC-005
- **ADR refs**: ADR-SYC-001
- **Acceptance Criteria**:
  - Given the standalone program connected, When a Patch then a Tone are chosen in the window, Then the window shows the names, numbers and values that the JX-10 sends.
  - Given a Patch chosen on the panel, When the window is read, Then it shows the number and the names of the JX-10.
- **Dependencies**: TASK-SYC-003
- **Assignee**: AI, with the owner for the panel
- **Verification**: 
- **Assumptions**: 
