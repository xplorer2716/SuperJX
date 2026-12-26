# PLAN-DOC-002: Architecture document

## Overview
Describes the whole program in one document, from its code and its decisions. No code of the program changes. Session without tests.

## References
- **Requirements**: RQ-DOC-004 to RQ-DOC-008
- **ADRs**: ADR-DOC-001. The document also cites ADR-BLD-001, ADR-PRM-001, ADR-MID-001, ADR-GUI-001, ADR-DAW-001, ADR-DSN-001, ADR-STA-001, ADR-STA-002

---

## Tasks

### TASK-DOC-002: Write the architecture document
- **Tier**: L
- **Status**: Done
- **Description**: Write `docs/architecture.md`, in English, with Mermaid diagrams and the pictures of TASK-DOC-003: static views, eight scenarios, then the traceability table. Add its link to `README.md`.
  Scenarios: start of the standalone program with its saved settings; edit by the user; change made on the JX-10; automation by the host; reload of a project; note and program change played from the controller; NRPN chosen while a function needs SysEx; loss of a port, then closing.
- **Requirement refs**: RQ-DOC-004, RQ-DOC-005, RQ-DOC-006
- **ADR refs**: ADR-DOC-001, ADR-BLD-001, ADR-PRM-001, ADR-MID-001, ADR-GUI-001, ADR-DAW-001, ADR-DSN-001, ADR-STA-001, ADR-STA-002
- **Acceptance Criteria** (Gherkin): those of RQ-DOC-004, RQ-DOC-005 and RQ-DOC-006.
- **Dependencies**: TASK-DOC-003
- **Assignee**: AI
- **Verification**: `check_document.py`: no fault, table up to date. `render_mermaid.cjs`: 14 blocks (15 since TASK-DOC-004), 0 refused; all the pictures looked at. Each scenario written from the functions of the code, read whole for the session, the relay, the ports and the processor. Verified by a second agent, see TASK-DOC-004. Not looked at on GitHub. No code of the program changed, so no test was run.
- **Assumptions**: Document in English (AGENTS.md). Differences with the ADR diagrams are told in its section 7, and the ADRs are left as they are.

### TASK-DOC-003: Build the document tools
- **Tier**: L
- **Status**: Done
- **Description**: Write the skill `architecture-doc`: model of the code read by tree-sitter, drawing of the dense static views with ELK and matplotlib, traceability table, check of the document.
- **Requirement refs**: RQ-DOC-006, RQ-DOC-007, RQ-DOC-008
- **ADR refs**: ADR-DOC-001
- **Acceptance Criteria** (Gherkin): those of RQ-DOC-007 and RQ-DOC-008.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Pictures drawn twice: same bytes. An unknown class in `views.json` stops the drawing and is named. An unknown identifier, file, code name and diagram function, and a changed table, written on purpose: each one reported, exit code 1. Restored: "no fault", exit code 0. Requirements without code: RQ-CIN-005, RQ-GUI-019, RQ-SYX-010; without test: RQ-BLD-001, RQ-BLD-005, RQ-CIN-005. No automatic test was written nor run (session without tests).
- **Assumptions**: The tools are a skill of the project, as those of the fact index. Tried on Linux only.

### TASK-DOC-004: Correct the defects found by the verification
- **Tier**: L
- **Status**: Done
- **Description**: Correct the 10 blocking defects and the 14 minor ones found on commit ea47968 by an agent that wrote none of the change: false or missing statements of the document, a check that missed unknown names, wording of the requirements.
- **Requirement refs**: RQ-DOC-004 to RQ-DOC-008
- **ADR refs**: ADR-DOC-001
- **Acceptance Criteria** (Gherkin): Given each fault that the verification wrote on purpose, When the check is run, Then it is reported. Given each false statement found, When the document is read, Then it says what the code does.
- **Dependencies**: TASK-DOC-002, TASK-DOC-003
- **Assignee**: AI
- **Verification**: The same agent verified the corrections: 9 of the 10 blocking defects and 13 of the 14 minor ones confirmed (the first one for the point reported), and 9 new points, 3 of them blocking, corrected in their turn and not verified again by an agent. Faults written on purpose, those of the agent included: each one reported; correct names refused before: accepted. Document: "no fault", 15 Mermaid blocks, 0 refused. No code of the program changed, so no test was run.
- **Assumptions**: The difference between DEC-MID-006 and `SessionCore::sound()` is told in the document; amending the decision is left to the owner.
