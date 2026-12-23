# FTR-IDX-001: Source fact index

## Overview
A deterministic index of the information held in `agnos-process/0.facts/`. Agents query it instead of
re-reading the documents, and cite its identifiers (`FACT-<TRI>-<NNN>`) in process artifacts and code.

## Stakeholders
- **Owner**: Project maintainer
- **Consumers**: AI agents working on the project (sole readers of the index)

---

## Functional Requirements

### RQ-IDX-001: Fact extraction from source documents
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the generator runs, the fact index SHALL hold at least one fact for each file of `agnos-process/0.facts/`, split by section, table row, code symbol or patch according to the file format.
- **Rationale**: An agent must reach one piece of information without loading a whole document.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the files of `agnos-process/0.facts/`, When the generator runs, Then each file is the source of at least one active fact.
  - Given the NRPN sheet, When the generator runs, Then the row "DCO 1 Range" is one fact holding its CC value and its A, B and A+B NRPN numbers.
- **Dependencies**: None

### RQ-IDX-002: Permanent fact identifier assignment
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The fact index SHALL give each fact a unique identifier `FACT-<TRI>-<NNN>` that is never renumbered nor assigned to another fact.
- **Rationale**: Identifiers are cited in artifacts and code, so they must stay valid when documents change.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an existing index, When a source file is added and the generator runs, Then every earlier fact keeps its identifier.
  - Given an indexed fact whose source is removed, When the generator runs, Then the fact is marked retired and its identifier is not reused.
- **Dependencies**: RQ-IDX-001

### RQ-IDX-003: Source location of each fact
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The fact index SHALL record for each fact its source file and its position in that file (page, row, line range or byte range).
- **Rationale**: A fact must be checkable against the original document.
- **Priority**: Must
- **Acceptance Criteria**: Given any active fact, When it is displayed, Then its source file and its position are shown.
- **Dependencies**: RQ-IDX-001

### RQ-IDX-004: Version control of intermediate text
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a source needs a conversion before indexing, the generator SHALL store the converted text in a version-controlled file and reuse it as long as the source file is unchanged.
- **Rationale**: OCR and conversion results depend on tool versions; storing them keeps the index reproducible and avoids repeating slow work.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a scanned manual already converted, When the generator runs with the source unchanged, Then no OCR is executed.
  - Given a clone of the repository on a computer without Tesseract, When the generator runs, Then it produces the same index.
- **Dependencies**: RQ-IDX-001

### RQ-IDX-005: Code symbol extraction by tree-sitter
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a source file is program code, the generator SHALL create one fact per type, method, property, field and enumeration declared in it, using tree-sitter.
- **Rationale**: Symbols are the natural search unit of code; tree-sitter is a constraint set by the project owner.
- **Priority**: Must
- **Acceptance Criteria**: Given the GB800 source file `JXToneConstants.cs`, When the generator runs, Then each constant it declares is a fact with its qualified name and line range.
- **Dependencies**: RQ-IDX-001

### RQ-IDX-006: Patch file decoding
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a source file is a `.syx` file, the generator SHALL create one fact holding its message types, format byte, group, sound name and size.
- **Rationale**: The patches are the test data of the MIDI encoding.
- **Priority**: Must
- **Acceptance Criteria**: Given `FLUTE.SYX`, When the generator runs, Then its fact holds the name "FLUTE", operation code `35` and format byte `21`.
- **Dependencies**: RQ-IDX-001

### RQ-IDX-007: Fact search by identifier or keyword
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN an agent gives an identifier or keywords, the search SHALL return the matching facts, ranked by relevance, limited to 10 results by default, with the identifier, source, position and excerpt of each.
- **Rationale**: Short answers preserve the agent's context.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the index, When an agent searches "cutoff NRPN", Then the NRPN sheet row "LPF Cutoff" is in the results.
  - Given an identifier, When an agent asks for it, Then the full text of that fact is returned.
  - Given a retired identifier, When an agent asks for it, Then the answer says that it is retired.
- **Dependencies**: RQ-IDX-002, RQ-IDX-003

### RQ-IDX-008: Undeclared source rejection
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a file of `agnos-process/0.facts/` belongs to no declared source, THEN the generator SHALL list it, write nothing and end with a non-zero exit code.
- **Rationale**: A document left out of the index silently would be taken as absent information.
- **Priority**: Must
- **Acceptance Criteria**: Given a new file outside every declared source, When the generator runs, Then its path is on the error stream and the index is unchanged.
- **Dependencies**: RQ-IDX-001

### RQ-IDX-009: Low-confidence marking of OCR facts
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a fact comes from OCR text, the fact index SHALL mark it as OCR and the search SHALL show that mark.
- **Rationale**: OCR confuses characters such as `0` and `O`; these values must be checked on the source page before use.
- **Priority**: Must
- **Acceptance Criteria**: Given a fact from the MKS-70 manual, When it is displayed, Then the OCR mark is visible.
- **Dependencies**: RQ-IDX-004

### RQ-IDX-012: Markdown item extraction
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a source file is a Markdown document, the generator SHALL create one fact per titled section and one fact per list item that starts with an artifact identifier, each with its line range.
- **Rationale**: The process documents of a comparable project hold one requirement or decision per section or list item.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the Xplorer requirement file RQ-FMW, When the generator runs, Then RQ-FMW-040 is one fact that holds its whole text.
  - Given a code block that holds a line starting with `#`, When the generator runs, Then that line is not a title.
- **Dependencies**: RQ-IDX-001, RQ-IDX-003

### RQ-IDX-013: C++ symbol extraction
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a source file is C++ code, the generator SHALL create one fact per type, function, field, constant, alias, enumeration value and test scenario declared in it, using tree-sitter.
- **Rationale**: The Xplorer editor has the same C++ and JUCE stack as this project; an agent must reach one function or one test without loading the file.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given `AbstractControllerWorker.cpp`, When the generator runs, Then `AbstractController::workerThreadProc` is a fact with its body and line range.
  - Given `AbstractControllerTests.cpp`, When the generator runs, Then each `SCENARIO` is a fact titled by its description.
  - Given the C# facts of the earlier index, When the generator runs, Then they are unchanged.
- **Dependencies**: RQ-IDX-005

### RQ-IDX-014: Origin of copied projects
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: Each project copied into `agnos-process/0.facts/` from a repository SHALL hold a file that gives its address, commit, licence and copy rule.
- **Rationale**: The index must be reproducible, and the copy must respect the licence and be updatable.
- **Priority**: Must
- **Acceptance Criteria**: Given the Xplorer copy, When its origin file is read, Then it gives the address, the commit, the licence and the list of the excluded parts.
- **Dependencies**: RQ-IDX-010

### RQ-IDX-015: Separation of reference projects
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN an agent searches by keyword without naming a source, the search SHALL return only the facts of the JX-10 sources and give the number of matching facts of the reference projects.
- **Rationale**: Without separation, "MIDI channel", "display" and "patch name" gave 8 to 10 Xplorer facts out of 10 and hid the answer on the JX-10.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the Xplorer sources, When "MIDI channel" is searched, Then no result comes from Xplorer and their number is given.
  - Given the reference option, When the same words are searched, Then all the results come from Xplorer.
- **Dependencies**: RQ-IDX-007, RQ-IDX-014

---

## Non-Functional Requirements

### RQ-IDX-010: Index generation reproducibility
- **Category**: Non-Functional
- **NFR Type**: Reliability
- **EARS Type**: Ubiquitous
- **Statement**: The generator SHALL produce a byte-identical index from identical sources, intermediate texts and previous index.
- **Metric**: 0 differing bytes between two consecutive runs
- **Measurement Method**: Run the generator twice and compare the SHA-256 of the index
- **Priority**: Must
- **Acceptance Criteria**: Given an up-to-date index, When the generator runs again, Then the index file is unchanged.
- **Dependencies**: RQ-IDX-002, RQ-IDX-004

### RQ-IDX-011: Fact search response time
- **Category**: Non-Functional
- **NFR Type**: Performance
- **EARS Type**: Ubiquitous
- **Statement**: The search SHALL answer a query in less than 1 second, process start included.
- **Metric**: Response time < 1 s for each of 20 queries, search cache already built
- **Measurement Method**: Timed run of 20 different queries from the command line
- **Priority**: Should
- **Acceptance Criteria**: Given a built search cache, When 20 queries run one after the other, Then each ends in less than 1 second.
- **Dependencies**: RQ-IDX-007
