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
- **Assumptions**: Photographs are described in Markdown and not read by OCR, which gives neither shapes nor colours; no change of the generator. The photographs stay out of Git, since they are temporary.
