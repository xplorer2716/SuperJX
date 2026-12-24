# PLAN-STA-002: Standalone application shell

## Overview
Application and window of the standalone program made by the project, with a menu bar and without audio. The controller input and the
settings kept between two runs (RQ-STA-001 to RQ-STA-015) stay without a plan, as the owner decided.

## References
- **Requirements**: RQ-STA-016, RQ-STA-017, RQ-GUI-014, RQ-MID-005, RQ-DSN-008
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
