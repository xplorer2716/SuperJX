# PLAN-IDX-003: JX-10 photograph facts

## Overview
Adds the photographs of a JX-10 to the fact index, as a source for the design system (FTR-DSN-001).

## References
- **Requirements**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003, RQ-IDX-008, RQ-IDX-010 (FTR-IDX-001)
- **ADRs**: ADR-IDX-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-IDX-009: Index the JX-10 photographs
- **Tier**: M
- **Status**: Done
- **Description**: Source `PHO` for the folder `images`, with a Markdown file that describes the photographs by subject, and the rebuilt index.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003, RQ-IDX-008, RQ-IDX-010
- **ADR refs**: ADR-IDX-001 (DEC-IDX-003, DEC-IDX-005, DEC-IDX-008)
- **Acceptance Criteria**:
  - Given the 31 photographs, When the index is built, Then each one has an active fact and is named in at least one description.
  - Given the earlier facts, When the index is rebuilt, Then their lines do not change; and a second run gives the same bytes.
  - Given the words "fluorescent display colour", "button text colours" or "tone edit map", When they are searched, Then a `PHO` description is in the results.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: 56 new facts, the 5594 earlier lines identical, second run byte-identical; the 31 photographs are named in the descriptions. The three searches give a `PHO` description. Tests of both skills: 49 OK, 0 skipped. Descriptions reviewed by a second agent on the 31 photographs: 10 remarks corrected.
- **Assumptions**: Photographs are described in Markdown and not read by OCR, which gives neither shapes nor colours; no change of the generator.

### TASK-IDX-010: Index two more photographs
- **Tier**: M
- **Status**: Done
- **Description**: Photographs `jx-10-display.jpg` (lit display, close) and `jx-10-back1.jpg` (whole rear panel) added to the source `PHO`, with their descriptions, and the rebuilt index.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003, RQ-IDX-008, RQ-IDX-010
- **ADR refs**: ADR-IDX-001 (DEC-IDX-003, DEC-IDX-005, DEC-IDX-008)
- **Acceptance Criteria**:
  - Given both photographs, When the index is built, Then each one has an active fact and is named in at least one description.
  - Given the earlier facts, When the index is rebuilt, Then none is retired, and a second run gives the same bytes.
  - Given the words "lit display unlit segments" or "rear panel MIDI THRU PROTECT", When they are searched, Then a description of the new photographs is in the results.
- **Dependencies**: TASK-IDX-009
- **Assignee**: AI
- **Verification**: 7 new facts, FACT-PHO-057 to FACT-PHO-063; none retired; 5 earlier descriptions changed in their text (FACT-PHO-005 to FACT-PHO-008, FACT-PHO-012), 20 others in their line numbers only; second run byte-identical. Both searches give the new descriptions. Tests of both skills: 49 of 49 passed, 0 skipped. The response time test (RQ-IDX-011) failed twice while the machine was at 100 % load, with the earlier index as slow as the new one, then passed on a calm machine.
- **Assumptions**: FACT-PHO-012 now says that unlit segments are visible on a lit display; the design system, which says the opposite, is not changed by this task. Both photographs belong to the owner of the project.

### TASK-IDX-011: Index the owner's display photographs
- **Tier**: M
- **Status**: Done
- **Description**: Eight photographs of the lit display, folder `images/display`, added to the source `PHO` with their descriptions; corrected column and point measurements in the descriptions of TASK-IDX-010.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003, RQ-IDX-008, RQ-IDX-010
- **ADR refs**: ADR-IDX-001 (DEC-IDX-003, DEC-IDX-005, DEC-IDX-008)
- **Acceptance Criteria**:
  - Given the eight photographs, When the index is built, Then each one has an active fact and is named in at least one description.
  - Given the earlier facts, When the index is rebuilt, Then none is retired, and a second run gives the same bytes.
  - Given the words "display character shapes" or "segment geometry diagonals", When they are searched, Then a description of the new photographs is in the results.
- **Dependencies**: TASK-IDX-010
- **Assignee**: AI
- **Verification**: 13 new facts, FACT-PHO-064 to FACT-PHO-076, none retired, second run byte-identical; the eight files are named in the descriptions, and both searches give them. Tests of both skills: 49 of 49 passed, 0 skipped. Descriptions compared with the photographs by a second agent: 8 remarks, all corrected.
- **Assumptions**: The photographs belong to the owner of the project, who took them. The stored character of the full stop is to be checked on the hardware.

### TASK-IDX-012: Index the hardware check reports
- **Tier**: M
- **Status**: Done
- **Description**: New source `HWT` for the folder `hardware`: both reports of the owner's JX-10 and a description of what they show, with the origin of the differences with the manuals.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003, RQ-IDX-010
- **ADR refs**: ADR-IDX-001 (DEC-IDX-003, DEC-IDX-005)
- **Acceptance Criteria**:
  - Given both reports, When the index is built, Then each one has an active fact and its content can be searched.
  - Given the earlier facts, When the index is rebuilt, Then none is retired, and a second run gives the same bytes.
- **Dependencies**: TASK-MID-007
- **Assignee**: AI
- **Verification**: 133 new facts, FACT-HWT-001 to FACT-HWT-133, none retired, second run byte-identical; the search "origin 51 bytes Patch Roland manual error" gives FACT-HWT-133 first. Tests of both skills: 49 of 49 passed, 0 skipped. The clean copy showed that `.gitignore` left both reports out: corrected.
- **Assumptions**: The MKS-70 messages with the Roland ROM v1.08 come from a web page, cited and not copied; the bytes of its Patch message were counted again. Why Roland wrote 51 is not known.

### TASK-IDX-013: Index the whole Patch report
- **Tier**: M
- **Status**: Done
- **Description**: Third report of the owner's JX-10 in the source `HWT`, with what it shows and what it does not.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003, RQ-IDX-010
- **ADR refs**: ADR-IDX-001 (DEC-IDX-003, DEC-IDX-005)
- **Acceptance Criteria**:
  - Given the report, When the index is built, Then it has an active fact and its content can be searched.
  - Given the earlier facts, When the index is rebuilt, Then none is retired, and a second run gives the same bytes.
- **Dependencies**: TASK-IDX-012, TASK-MID-009
- **Assignee**: AI
- **Verification**: 61 new facts, none retired, among them FACT-HWT-134 and FACT-HWT-135 for the findings; second run byte-identical. Tests of both skills: 49 of 49 passed, 0 skipped.
- **Assumptions**: The Patch edit mode comes from what the owner said after the test; the report does not hold it.

### TASK-IDX-014: Remove the photographs under copyright
- **Tier**: M
- **Status**: Done
- **Description**: The 31 photographs `*-1024x681.jpg`, which are not free of rights, leave the folder `images`; their written descriptions stay. Asked by the owner on 2026-12-28.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003
- **ADR refs**: ADR-IDX-001 (DEC-IDX-003, DEC-IDX-008)
- **Acceptance Criteria**:
  - Given the folder `images`, When its files are listed, Then only the photographs of the owner and the descriptions are left.
  - Given the facts of the descriptions, When the index is rebuilt, Then none is retired; only those of the deleted files are.
  - Given the project, When the retired identifiers are searched, Then nothing cites them.
- **Dependencies**: TASK-IDX-009
- **Assignee**: AI
- **Verification**: 31 files deleted; left: `jx-10-back1.jpg`, `jx-10-display.jpg`, the folder `display` and the descriptions. Index: 31 facts retired, those of the files, 2 changed (FACT-PHO-005 for the rights, FACT-PHO-007), 0 lost; second run byte-identical. `git grep` finds no citation of the 31 outside of the index.
- **Assumptions**: The history of Git still holds the photographs, on GitHub too: it is to be rewritten before any publication of the repository.

### TASK-IDX-015: Retire the files removed by the owner
- **Tier**: M
- **Status**: Done
- **Description**: The owner deleted `jx-10-back1.jpg`, and the manual and the program of the PG-8X, on 2026-12-28: the index follows. The description of the photograph stays.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003
- **ADR refs**: ADR-IDX-001 (DEC-IDX-003, DEC-IDX-008)
- **Acceptance Criteria**: Given the index rebuilt, When the retired facts are read, Then they are those of the three files; and nothing cites them.
- **Dependencies**: TASK-IDX-014
- **Assignee**: AI
- **Verification**: 23 facts retired (photograph 1, manual 21, program 1), 2 changed (FACT-PHO-005, FACT-PHO-007), 0 lost; second run identical; no file outside the facts cites a retired one.
- **Assumptions**: The converted text of the manual stays in the index folder, as the descriptions of the photographs do.
