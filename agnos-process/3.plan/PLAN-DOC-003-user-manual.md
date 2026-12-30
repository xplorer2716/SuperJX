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
- **Status**: Done
- **Description**: Text of the manual and its drawings. Pictures of the choice of the ports, made by a tool without a pointer nor a MIDI device, title and index: asked by the owner on 2026-12-30, after reading it. The README no longer says that there is no release.
- **Requirement refs**: RQ-DOC-009, RQ-DOC-001
- **ADR refs**: ADR-DOC-002 (DEC-DOC-006)
- **Acceptance Criteria**: those of RQ-DOC-009.
- **Dependencies**: TASK-DAW-008 for the chapter of the plugin
- **Assignee**: AI, the text being read by the owner
- **Verification**: Read by the owner on 2026-12-30, before the title, the pictures of the ports, the table of their names and the index were added. The main texts of the interface that it quotes are found in the source code by a test. Pictures made by `superjx_manual_pictures`, with the names that Windows gives to the devices of the owner. Not verified: the menus of FL Studio and of Cubase, written without these programs, and the steps for macOS and Linux beyond those of the release notes.
- **Assumptions**: None

### TASK-DOC-012: Make the PDF of the manual
- **Tier**: L
- **Status**: Done
- **Description**: Command that makes the PDF, its template and its tests.
- **Requirement refs**: RQ-DOC-010
- **ADR refs**: ADR-DOC-002
- **Acceptance Criteria**: those of RQ-DOC-010.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: 9 tests of the source, the pictures, the links, the marks and the refusals; `plugin` 435 of 435 and clean copy of `core` 232 of 232, none skipped. PDF of 15 pages made on Windows and looked at, before a last sentence was changed on page 4. Each of the 101 references of the index leads to a page that has its word. A picture removed on purpose: named, exit code 1. macOS and Linux: not tried yet, seen with TASK-CIN-008.
- **Assumptions**: A4 pages.

### TASK-CIN-008: Deliver the manual
- **Tier**: L
- **Status**: In Progress
- **Description**: PDF in each archive and beside them in the pre-releases and releases; a change of the manual alone starts the workflows.
- **Requirement refs**: RQ-CIN-010, RQ-CIN-014
- **ADR refs**: ADR-DOC-002 (DEC-DOC-008), ADR-CIN-002
- **Acceptance Criteria**: those of RQ-CIN-010 and RQ-CIN-014, seen on GitHub.
- **Dependencies**: TASK-DOC-011, TASK-DOC-012
- **Assignee**: AI, except the merges and the start of `cut-deployment` (owner)
- **Verification**: Tests of both scripts seen failing on the earlier scripts (10 checks), then passed (0 failure), with a false `gh`. Script of the action `make-manual` run on Windows in 12 s, as GitHub runs it. Both packages are locked by their hashes. Not seen yet: the workflows on GitHub, macOS and Linux included, a pre-release and a release.
- **Assumptions**: None
