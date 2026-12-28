# PLAN-DOC-001: Project presentation

## Overview
Documents read first by a visitor, before the repository becomes public.

## References
- **Requirements**: RQ-DOC-001 to RQ-DOC-003
- **ADRs**: None

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-DOC-001: Write the public README
- **Tier**: M
- **Status**: Done
- **Description**: New `README.md` with a capture of the program, the command that makes this capture, and the section of `CONTRIBUTING.md` on AGNOS. The README of the Xplorer editor gives ideas of content, not its text.
- **Requirement refs**: RQ-DOC-001 to RQ-DOC-003
- **ADR refs**: None
- **Acceptance Criteria**: those of RQ-DOC-001 to RQ-DOC-003.
- **Dependencies**: TASK-BLD-004
- **Assignee**: AI
- **Verification**: The commands of the section "Build", run in a new copy on Linux: configured and built in 6 minutes, program and `SuperJX.vst3` in the folder given. Picture made twice by `checks.sh picture`, looked at. Every link of the documents of the root to a file of the project leads to a file; the anchors were read. No code changed, so no test was run again.
- **Assumptions**: AGNOS is mandatory for every change, with or without an AI assistant. The sound of the picture is an example, not one of a JX-10. The VST3 folders are the usual ones of each system, not tried. A short README was asked by the owner.

### TASK-DOC-005: Make the README picture on Windows
- **Tier**: M
- **Status**: Done
- **Description**: `picture.ps1`, asked by the owner on 2026-12-28, makes the picture of the README with the sound of `set_example_sound.sh`, on the computer where the program is developed. New picture, with the program numbers.
- **Requirement refs**: RQ-DOC-002
- **ADR refs**: None
- **Acceptance Criteria**: that of RQ-DOC-002, on Windows; and given the settings of the user, When the command ends, Then they are unchanged.
- **Dependencies**: TASK-DOC-001, TASK-SYC-003
- **Assignee**: AI
- **Verification**: Run twice, picture looked at: same sound as the earlier picture, names and values. SHA-1 of `settings.json` the same before and after. Refusal seen while SuperJX runs.
- **Assumptions**: The numbers are `--`, since no JX-10 is connected for the picture. No automatic test: the script moves the real pointer.

### TASK-DOC-006: Complete the README with the present features
- **Tier**: M
- **Status**: Done
- **Description**: The README tells the features that it left out, the first trial in a host and the setup of its MIDI ports, and leads to the repository of the AGNOS plugin.
- **Requirement refs**: RQ-DOC-001, RQ-DOC-003
- **ADR refs**: None
- **Acceptance Criteria**: those of RQ-DOC-001; and given the word AGNOS in the README, When its link is followed, Then the repository of the plugin opens.
- **Dependencies**: TASK-DOC-001, TASK-SYC-007
- **Assignee**: AI
- **Verification**: Each addition compared with `CHANGELOG.md`, the requirements and the texts of the menus in the code. The local links lead to files, and the AGNOS repository is public. No code changed, so no test was run again.
- **Assumptions**: The setup in a host is that given by the owner for FL Studio; other hosts are taken to need the same.
