# PLAN-IDX-002: Xplorer reference facts

## Overview
Adds the Xplorer editor (Oberheim Xpander, same C++/JUCE stack) to the fact index, as a reference for the architecture,
the MIDI message queue and the tests of this project.

## References
- **Requirements**: RQ-IDX-001, RQ-IDX-003, RQ-IDX-010, RQ-IDX-012, RQ-IDX-013, RQ-IDX-014, RQ-IDX-015 (FTR-IDX-001)
- **ADRs**: ADR-IDX-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-IDX-006: Extract Markdown facts
- **Tier**: M
- **Status**: Done
- **Description**: Splitter for Markdown sections and identified list items, with line ranges.
- **Requirement refs**: RQ-IDX-003, RQ-IDX-012
- **ADR refs**: ADR-IDX-001 (DEC-IDX-008)
- **Acceptance Criteria**:
  - Given list items that start with an identifier, When extracted, Then each one is a fact with its whole text and lines.
  - Given a code block with a `#` line, When extracted, Then it opens no section.
- **Dependencies**: TASK-IDX-005
- **Assignee**: AI
- **Verification**: test_markdown 3 OK, 0 skipped: items with their whole text and lines, code block ignored, long section split without loss. Rebuild: 1439 facts unchanged.
- **Assumptions**: None

### TASK-IDX-007: Extract C++ symbols
- **Tier**: L
- **Status**: Done
- **Description**: Language profiles in the code extractor, with the C++ profile and its test scenarios, the Python profile, and the plain text formats of the display study.
- **Requirement refs**: RQ-IDX-005, RQ-IDX-013
- **ADR refs**: ADR-IDX-001 (DEC-IDX-005, DEC-IDX-009)
- **Acceptance Criteria**:
  - Given a method defined in a `.cpp` file, When extracted, Then its fact has its qualified name, body and lines.
  - Given a `SCENARIO`, When extracted, Then its fact has its description as title and its tags in its text.
  - Given a Python script, When extracted, Then each function is a fact.
  - Given a YAML file or a generated table, When extracted, Then its text is a fact.
  - Given the existing C# facts, When the index is rebuilt, Then none changes.
- **Dependencies**: TASK-IDX-005
- **Assignee**: AI
- **Verification**: test_cpp 4, test_python 1, test_structured 6, test_documents 16: all OK, 0 skipped. Rebuild: 0 new, 0 changed, 1439 unchanged, 0 retired. The real Xplorer files are checked in TASK-IDX-008.
- **Assumptions**: None

### TASK-IDX-008: Index Xplorer reference project
- **Tier**: L (re-tiered from M: DEC-IDX-011 added)
- **Status**: Done
- **Description**: Partial copy of the repository, display study included, with its origin file and the rule on code reuse, its four declared sources, their separation in the search, and the rebuilt index.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-010, RQ-IDX-014, RQ-IDX-015
- **ADR refs**: ADR-IDX-001 (DEC-IDX-003, DEC-IDX-010, DEC-IDX-011)
- **Acceptance Criteria**:
  - Given the copy, When the index is built, Then each file is the source of at least one active fact.
  - Given the 1439 earlier facts, When the index is rebuilt, Then their identifiers and texts do not change.
  - Given a question on the JX-10, When searched, Then the JX-10 sources are not hidden by those of Xplorer.
- **Dependencies**: TASK-IDX-006, TASK-IDX-007
- **Assignee**: AI
- **Verification**: 7 test files, 49 tests OK, 0 skipped. 202 files copied, each with an active fact; 4154 new facts; the 1439 earlier lines are identical; second run byte-identical. "MIDI channel", "display" and "patch name" give no Xplorer fact and tell their number; each of the 20 queries takes less than 1 s.
- **Assumptions**: Separating the reference projects in the search is within the approved criterion "not hidden by those of Xplorer".
