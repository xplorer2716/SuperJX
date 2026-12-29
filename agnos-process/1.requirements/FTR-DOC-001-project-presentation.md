# FTR-DOC-001: Project presentation

## Overview
What a person who discovers the repository reads first, before it becomes public. Asked by the owner on 2026-12-25.

Since 2026-12-26, also the architecture of the program, for whoever changes its code. Asked by the owner.

Since 2026-12-30, also the user manual, for the musician who uses the program. Asked by the owner.

Out of scope: a web site, and the removal of the material that cannot be published.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: Users of a JX-10, contributors and their AI agents

---

## Functional Requirements

### RQ-DOC-001: Presentation of the program in the README
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The `README.md` of the project SHALL tell what SuperJX does and does not do yet, show its window, and explain how to install it, use it, get help and contribute.
- **Rationale**: Asked by the owner. A reader must know, before installing the program, what was tried on a real JX-10 and what was not. Amended on 2026-12-28: tested by the owner, the program is no longer called experimental.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a feature written as available, When the requirements and `CHANGELOG.md` are read, Then it exists in the program.
  - Given a limit of the program known by the plans, When the README is read, Then it is there if a user would meet it.
  - Given a reader with the prerequisites, When the commands of the README are run in their order, Then the program and the plugin are built.
  - Given a link to a file of the project, When it is followed, Then the file exists.
- **Dependencies**: RQ-BLD-001, RQ-BLD-002

### RQ-DOC-002: Picture of the window in the README
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The picture of the README SHALL be a capture of the standalone program, made by a command of the project.
- **Rationale**: A mockup would promise something else than the program. The command allows the picture to be made again when the look changes.
- **Priority**: Should
- **Acceptance Criteria**: Given a change of the look, When the command is run, Then it writes a new picture of the program with the same sound, without any other action.
- **Dependencies**: RQ-DOC-001, RQ-GUI-001

### RQ-DOC-003: Process of the contributions
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: `README.md` and `CONTRIBUTING.md` SHALL say that the AGNOS process is mandatory for the contributions, what it asks, and how to install its plugin.
- **Rationale**: Asked by the owner. The traceability of the project is lost as soon as one change does not follow it.
- **Priority**: Must
- **Acceptance Criteria**: Given a contributor who does not know AGNOS, When `CONTRIBUTING.md` is read, Then the order of the work, the place of each document and the installation command of the plugin are known.
- **Dependencies**: RQ-DOC-001

### RQ-DOC-004: Static architecture in one document
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The file `docs/architecture.md` SHALL describe the context of the program, its layers with their allowed dependencies, the classes listed in the `views.json` of its tools with their relations, its threads, its stored data and its deliverables, with a diagram for each of these views.
- **Rationale**: Asked by the owner. Each ADR shows one subject: nothing shows the whole.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a class, a function or a file named in the document, When it is searched in the source code, Then it exists.
  - Given an arrow between two layers, When the `CMakeLists.txt` files and the includes are read, Then the dependency exists.
  - Given a difference between an ADR and the code, When the document is read, Then it describes the code and tells the difference.
- **Dependencies**: RQ-DOC-001, RQ-BLD-004, ADR-BLD-001

### RQ-DOC-005: Main scenarios of the architecture
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The file `docs/architecture.md` SHALL describe the dynamic behaviour by eight scenarios (start of the standalone program, change by the user, change on the JX-10, automation by the host, reload of a project, notes and program change from the controller, function without a transport, loss of a port with the closing), each with a sequence diagram that tells the thread of each step and the objects of RQ-DOC-004 that take part.
- **Rationale**: Asked by the owner. The program works with several threads: the classes alone do not show who calls whom, nor when.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a scenario, When its calls are followed in the source code, Then they occur in the order of the diagram, on the thread that it gives.
  - Given a diagram of the document, When it is drawn by Mermaid, Then there is no error.
- **Dependencies**: RQ-DOC-004, ADR-MID-001, ADR-DAW-001, ADR-STA-002

### RQ-DOC-006: Traceability of the architecture document
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The file `docs/architecture.md` SHALL cite, in each view and scenario, the requirements and decisions that explain it, and hold a table that leads from each feature to its requirements, decisions, source files and tests.
- **Rationale**: Asked by the owner. The identifiers already exist in the process and in the code: the document joins them, without a second copy of their text.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an identifier cited in the document, When it is searched in `agnos-process/process.idx.md`, Then it exists there.
  - Given a file in the table, When it is opened, Then it cites a requirement or a decision of its row.
  - Given a requirement of the program that no source file cites, When the table is read, Then this gap is told.
- **Dependencies**: RQ-DOC-004, RQ-DOC-005

### RQ-DOC-007: Static diagrams drawn from the code
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The dense static diagrams of `docs/architecture.md` SHALL be drawn by a command of the project, which reads the classes, their relations and the includes in the source code.
- **Rationale**: Asked by the owner (tree-sitter, ELK and matplotlib, 2026-12-26). A relation that is read cannot be invented, and the picture can be made again after a change.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given a class of a view that the code no longer has, When the command is run, Then it stops and names the class.
  - Given an unchanged code, When the command is run twice, Then the pictures have the same bytes.
- **Dependencies**: RQ-DOC-004, ADR-DOC-001

### RQ-DOC-008: Check of the architecture document
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN its check is run, the project SHALL report each identifier, file, link or code name cited by the text or the diagrams of `docs/architecture.md` that does not exist, within the limits written in the `SKILL.md` of its tools, a traceability table that is not up to date, and each requirement that nothing cites.
- **Rationale**: Asked by the owner. Without a check, the document would become wrong at the first change of a name.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given an unknown identifier, file or name written in the document, When the check is run, Then it names it and fails.
  - Given a requirement without any citation in the code or in the tests, When the check is run, Then it is listed, without a failure.
- **Dependencies**: RQ-DOC-006, ADR-DOC-001

### RQ-DOC-009: User manual
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The project SHALL hold in `docs/manual/` a user manual in English that leads a musician without technical knowledge from the prerequisites to a first edited sound, with the choice between the standalone program and the plugin, the installation, the MIDI ports in both modes, the main actions, the help by symptom and a glossary.
- **Rationale**: Asked by the owner on 2026-12-29. The README describes the repository, for whoever discovers it; the manual goes with the program. The MIDI ports are the hardest part for a musician: the input of the computer is the output of the synthesizer, and SuperJX has up to three ports.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the manual, When it is opened, Then its title is its first line.
  - Given the choice of the ports, When its chapters are read, Then pictures of the program show it in both modes, with ports named as those of a real interface, made by a command of the project.
  - Given a text of the interface quoted in the manual, When the program is read, Then it is written in the same way.
  - Given each MIDI port of SuperJX, When its chapter is read, Then its role, its cable and the mode that has it are given, with a drawing for each use.
  - Given something that was not tried, such as macOS with a MIDI device, When the manual speaks of it, Then it says so.
  - Given a message of failure that SuperJX can show, When the chapter of the symptoms is read, Then its meaning and what to do are there.
  - Given a word such as SysEx, NRPN, channel or port, When it is used for the first time, Then it is explained there or in the glossary.
- **Dependencies**: RQ-DOC-001, RQ-GUI-014, RQ-STA-001, RQ-STA-013, RQ-DAW-018

### RQ-DOC-010: PDF of the user manual
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN its command is run with a version, the project SHALL make the PDF of the manual from its Markdown source, with the version on its cover, a table of contents, bookmarks, page numbers, its pictures and an alphabetical index, on Windows, macOS and Linux.
- **Rationale**: Asked by the owner: an editable format first, then a conversion. Markdown is read and corrected on GitHub, and a change is readable in Git. The PDF is not versioned, since it can always be made again.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the source, When the command is run, Then one PDF is written, whose text holds the version and the title of every chapter.
  - Given a word of the index, When its pages are read, Then the word is on each of them.
  - Given a missing picture or a link to a missing chapter, When the command is run, Then it fails and names it.
- **Dependencies**: RQ-DOC-009, ADR-DOC-002
