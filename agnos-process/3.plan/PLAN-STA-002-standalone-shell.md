# PLAN-STA-002: Standalone application shell

## Overview
Application and window of the standalone program made by the project, with a menu bar, without audio, and with its MIDI settings kept
between two runs. The controller input and what depends on it (RQ-STA-001, RQ-STA-002, RQ-STA-005 to RQ-STA-015) stay without a
plan, as the owner decided.

## References
- **Requirements**: RQ-STA-003, RQ-STA-004, RQ-STA-016 to RQ-STA-018, RQ-GUI-014, RQ-MID-005, RQ-DSN-008
- **ADRs**: ADR-STA-001, ADR-GUI-001, ADR-DSN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-STA-002: Replace the standalone window of JUCE
- **Tier**: L
- **Status**: Not Started
- **Description**: Application without audio, window with the menus MIDI and Options, and the choice of the delay in the relay.
- **Requirement refs**: RQ-STA-016, RQ-STA-017
- **ADR refs**: ADR-STA-001 (DEC-STA-001 to DEC-STA-003), ADR-GUI-001 (DEC-GUI-002, DEC-GUI-005), ADR-DSN-001
- **Acceptance Criteria**: those of RQ-STA-016 and RQ-STA-017.
- **Dependencies**: TASK-GUI-009, TASK-DSN-006
- **Assignee**: AI
- **Verification**:
- **Assumptions**:

### TASK-STA-003: Keep the MIDI settings between two runs
- **Tier**: L
- **Status**: Not Started
- **Description**: MIDI settings as JSON text, restored at the start of the application and saved at each choice, whatever the menu or the key that made it; nothing of it in the plugin.
- **Requirement refs**: RQ-STA-003, RQ-STA-004, RQ-STA-018
- **ADR refs**: ADR-STA-001 (DEC-STA-004, DEC-STA-005), ADR-GUI-001 (DEC-GUI-002)
- **Acceptance Criteria**: those of RQ-STA-003, RQ-STA-004 and RQ-STA-018.
- **Dependencies**: TASK-STA-002
- **Assignee**: AI
- **Verification**:
- **Assumptions**:
