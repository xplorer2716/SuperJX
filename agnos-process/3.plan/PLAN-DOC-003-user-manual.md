# PLAN-DOC-003: User manual

## Overview
Manual for the musician who uses SuperJX, in Markdown, made into a PDF and delivered with the programs. Outline approved by the owner on 2026-12-29:
SuperJX in short; what you need; standalone program or plugin; installation; understanding the MIDI ports; setting each mode; first steps; help by
symptom; glossary.

## References
- **Requirements**: RQ-DOC-009, RQ-DOC-010, RQ-CIN-010, RQ-CIN-014
- **ADRs**: ADR-DOC-002, ADR-CIN-002

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-DOC-011: Write the user manual
- **Tier**: M
- **Status**: In Progress
- **Description**: Text of the manual and its drawings. Pictures of the choice of the ports, made by a tool without a pointer nor a MIDI device, title and index: asked by the owner on 2026-12-30, after reading it. The README no longer says that there is no release.
- **Requirement refs**: RQ-DOC-009, RQ-DOC-001
- **ADR refs**: ADR-DOC-002 (DEC-DOC-006)
- **Acceptance Criteria**: those of RQ-DOC-009.
- **Dependencies**: TASK-DAW-008 for the chapter of the plugin
- **Assignee**: AI, the text being read by the owner
- **Verification**: None yet
- **Assumptions**: None

### TASK-DOC-012: Make the PDF of the manual
- **Tier**: L
- **Status**: In Progress
- **Description**: Command that makes the PDF, its template and its tests.
- **Requirement refs**: RQ-DOC-010
- **ADR refs**: ADR-DOC-002
- **Acceptance Criteria**: those of RQ-DOC-010.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: None yet
- **Assumptions**: A4 pages.

### TASK-CIN-008: Deliver the manual
- **Tier**: L
- **Status**: Not Started
- **Description**: PDF in each archive and beside them in the pre-releases and releases; a change of the manual alone starts the workflows.
- **Requirement refs**: RQ-CIN-010, RQ-CIN-014
- **ADR refs**: ADR-DOC-002 (DEC-DOC-008), ADR-CIN-002
- **Acceptance Criteria**: those of RQ-CIN-010 and RQ-CIN-014, seen on GitHub.
- **Dependencies**: TASK-DOC-011, TASK-DOC-012
- **Assignee**: AI, except the merges and the start of `cut-deployment` (owner)
- **Verification**: None yet
- **Assumptions**: None
