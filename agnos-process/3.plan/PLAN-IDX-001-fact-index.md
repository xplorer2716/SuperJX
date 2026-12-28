# PLAN-IDX-001: Source fact index

## Overview
Delivers the generator, the search and their two skills, then the first index of `agnos-process/0.facts/`.

## References
- **Requirements**: RQ-IDX-001 to RQ-IDX-011 (FTR-IDX-001)
- **ADRs**: ADR-IDX-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-IDX-001: Build fact registry core
- **Tier**: L
- **Status**: Done
- **Description**: Source declaration, identifier assignment, retirement and deterministic writing of `facts.jsonl`, with the inventory extractor as first extractor.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-003, RQ-IDX-008, RQ-IDX-010
- **ADR refs**: ADR-IDX-001 (DEC-IDX-001, DEC-IDX-003, DEC-IDX-004)
- **Acceptance Criteria**:
  - Given an existing registry, When a file is added, Then earlier identifiers do not change.
  - Given a removed file, When the generator runs, Then its facts are retired and their numbers are not reused.
  - Given an undeclared file, When the generator runs, Then it is listed, nothing is written and the exit code is not zero.
  - Given unchanged inputs, When the generator runs twice, Then the registry is byte-identical.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: `python .claude/skills/facts-index/tests/test_registry.py`: 6 tests OK, 0 skipped, one or more per criterion; trial run on `0.facts`: 223 files, 223 facts.
- **Assumptions**: The trigram names the source, as recommended to the user, who left the choice open.

### TASK-IDX-002: Extract structured data facts
- **Tier**: M
- **Status**: Done
- **Description**: Extractors for C# code (tree-sitter), `.syx` files and the ODS sheet, repeated cells included.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-003, RQ-IDX-005, RQ-IDX-006
- **ADR refs**: ADR-IDX-001 (DEC-IDX-005)
- **Acceptance Criteria**:
  - Given `JXToneConstants.cs`, When extracted, Then each constant is a fact with its qualified name and line range.
  - Given `FLUTE.SYX`, When extracted, Then the name, operation code and format byte are in its fact.
  - Given the row "DCO 1 Range", When extracted, Then CC 0 and NRPN 0, 128 and 256 are in one fact.
- **Dependencies**: TASK-IDX-001
- **Assignee**: AI
- **Verification**: `test_structured.py`: 6 tests OK, 0 skipped, covering the 3 criteria; trial run: 248 fields and 58 methods, the same counts as the raw syntax trees, 124 patches, 44 NRPN rows.
- **Assumptions**: None

### TASK-IDX-003: Extract document text facts
- **Tier**: M
- **Status**: Done
- **Description**: Extractors for text PDF, HTML, scanned PDF and photographs, with version-controlled intermediate text and parallel OCR.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-003, RQ-IDX-004, RQ-IDX-009
- **ADR refs**: ADR-IDX-001 (DEC-IDX-005, DEC-IDX-006)
- **Acceptance Criteria**:
  - Given an intermediate text whose source is unchanged, When the generator runs, Then no conversion tool is called.
  - Given a scanned page, When extracted, Then its facts carry the page number and the OCR mark.
  - Given a manual page with headings, When extracted, Then each section is a separate fact.
- **Dependencies**: TASK-IDX-001
- **Assignee**: AI
- **Verification**: `test_documents.py`: 14 tests OK, 0 skipped, covering the 3 criteria; full run: 14 texts stored, 86 s with OCR, 0.8 s without conversion. The photograph test was moved to the specification page with the approval of the user: the first page holds "PG-800" only as a logo.
- **Assumptions**: None

### TASK-IDX-004: Build fact search
- **Tier**: M
- **Status**: Done
- **Description**: Command-line search on the SQLite FTS5 cache, by identifier or keywords, with standard-library Python only.
- **Requirement refs**: RQ-IDX-003, RQ-IDX-007, RQ-IDX-009, RQ-IDX-011
- **ADR refs**: ADR-IDX-001 (DEC-IDX-002)
- **Acceptance Criteria**:
  - Given the index, When "cutoff NRPN" is searched, Then the NRPN sheet row "LPF Cutoff" is in the results.
  - Given a changed registry, When a search runs, Then the cache is rebuilt first.
  - Given a retired identifier, When it is requested, Then the answer says so.
  - Given a built cache, When 20 queries run, Then each takes less than 1 second.
- **Dependencies**: TASK-IDX-001
- **Assignee**: AI
- **Verification**: `test_search.py`: 11 tests OK, 0 skipped, covering the 4 criteria on the real index; the 20 queries each took less than 1 s, about 0.2 s for the one timed alone.
- **Assumptions**: None

### TASK-IDX-005: Publish fact index skills
- **Tier**: M
- **Status**: Done
- **Description**: The two `SKILL.md` files, the `FACT` identifier rules in `agnos-process/project-rules.md`, and the first full index.
- **Requirement refs**: RQ-IDX-001, RQ-IDX-002, RQ-IDX-007, RQ-IDX-010
- **ADR refs**: ADR-IDX-001 (DEC-IDX-007)
- **Acceptance Criteria**:
  - Given the 223 files of `0.facts`, When the generator runs, Then each one is the source of at least one active fact.
  - Given a full index, When the generator runs again, Then `facts.jsonl` is byte-identical.
  - Given an agent that reads only a skill, When it follows it, Then it can generate the index or find a fact.
- **Dependencies**: TASK-IDX-002, TASK-IDX-003, TASK-IDX-004
- **Assignee**: AI
- **Verification**: `build_facts.py`: 223 files, each the source of an active fact, 1439 facts; second run byte-identical (same SHA-256); rebuilt byte-identical from a clone without Tesseract and with `core.autocrlf=true`. All 38 tests OK, 0 skipped. The commands of both `SKILL.md` files were run as written, except the creation of the environment, done earlier with the same commands.
- **Assumptions**: None
