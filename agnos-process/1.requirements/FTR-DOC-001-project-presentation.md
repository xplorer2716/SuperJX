# FTR-DOC-001: Project presentation

## Overview
What a person who discovers the repository reads first, before it becomes public. Asked by the owner on 2026-12-25.

Out of scope: a user manual, a web site, and the removal of the material that cannot be published.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: Users of a JX-10, contributors and their AI agents

---

## Functional Requirements

### RQ-DOC-001: Presentation of the program in the README
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The `README.md` of the project SHALL tell what SuperJX does and does not do yet, show its window, and explain how to install it, use it, get help and contribute.
- **Rationale**: Asked by the owner. The program is experimental: a reader must know, before building it, what was tried on a real JX-10 and what was not.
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
