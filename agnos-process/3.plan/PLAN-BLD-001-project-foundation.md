# PLAN-BLD-001: Project foundation

## Overview
Buildable project skeleton, parameter descriptions and SysEx codec, tested without hardware. The next plan covers
FTR-MID-001, FTR-TON-001 and FTR-PAT-001.

### Coverage of the specification

| Specification | Requirements | Remark |
|---|---|---|
| N3 | RQ-PRM-001 to RQ-PRM-006 | This plan |
| N4, section 6 | RQ-SYX-001 to RQ-SYX-010 | This plan |
| Section 2, section 8 | RQ-BLD-001 to RQ-BLD-006 | This plan; macOS not verifiable on the development machine |
| M1 to M6, N2 | RQ-MID-001 to RQ-MID-012 | Next plan |
| E2 to E5 | RQ-TON-001 to RQ-TON-004 | Next plan; E4 confirmed: identical value |
| P1 | RQ-PAT-001 to RQ-PAT-005 | Next plan |
| E1, N5 | RQ-DSN-001 to RQ-DSN-012, RQ-GUI-001 to RQ-GUI-016 | Written; needs its own plan, after an ADR on the window |
| E6 | Not written | No document gives a message that asks the JX-10 for its state: hardware test |
| D1 to D3 | RQ-DAW-001 to RQ-DAW-016 | Written; the plan follows a prototype in at least two hosts |
| L1 to L5, N1 | Not written | Needs a complete bulk dump of a JX-10, for the 48-byte Patch format |

## References
- **Requirements**: RQ-BLD-001 to RQ-BLD-008, RQ-PRM-001 to RQ-PRM-006, RQ-SYX-001 to RQ-SYX-010
- **ADRs**: ADR-BLD-001, ADR-PRM-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-BLD-001: Create the project skeleton
- **Tier**: L
- **Status**: Done
- **Description**: CMake project with its layers, strict warnings, tests and the check of the includes; build and test commands in `README.md`, `CONTRIBUTING.md` and `AGENTS.md`.
- **Requirement refs**: RQ-BLD-001, RQ-BLD-003, RQ-BLD-004, RQ-BLD-005
- **ADR refs**: ADR-BLD-001 (DEC-BLD-001, DEC-BLD-003 to DEC-BLD-006)
- **Acceptance Criteria**:
  - Given a new clone, When the documented commands run, Then the layers are built without warning and the tests pass.
  - Given a forbidden include in a lower layer, When the tests run, Then one fails and names the file.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Clean copy of the versioned files, documented commands: configure, build and 3 tests of 3 passed, 0 skipped; no compiler warning. Before the code, 2 tests of 3 failed. An include of editor/ added to jx10 makes a test fail and name jx10/Protocol.cpp; an unused variable stops the build (C2220). macOS: not checked, no machine.
- **Assumptions**: The test folder is `tests/structure`, since `.gitignore` excludes every folder named `build`; no format tool is imposed

### TASK-BLD-002: Add the plugin and standalone targets
- **Tier**: L
- **Status**: Done
- **Description**: `juce_add_plugin` target of category `Instrument|External` with a silent stereo output and an infinite tail, with the generic JUCE editor, without a visual choice of its own nor an open port, and the list of dependencies with their licences.
- **Requirement refs**: RQ-BLD-002, RQ-BLD-006
- **ADR refs**: ADR-BLD-001 (DEC-BLD-002), ADR-DAW-001 (DEC-DAW-001, DEC-DAW-002)
- **Acceptance Criteria**:
  - Given a complete build on Windows, When it ends, Then the VST3 bundle and the standalone program exist, and the latter opens and closes.
  - Given the list of dependencies, When compared with the build files, Then names, versions and licences match.
- **Dependencies**: TASK-BLD-001
- **Assignee**: AI
- **Verification**: Build of the plugin preset on Windows: VST3 bundle (Instrument, External, SDK 3.8.0) and standalone program produced; 20 tests of 20 passed, 0 skipped; with the stub, silence and tail tests failed. Standalone program started: window SuperJX after 750 ms, closed with exit code 0. DEPENDENCIES.md compared with CMakeLists.txt by a test. Not tried in a host; macOS not checked.
- **Assumptions**: Company `Xplorer`, as for the Xplorer editor, and product `SuperJX`: chosen by the owner (2026-12-23). Provisional identifiers, permanent once a version is published: bundle `io.github.xplorer2716.superjx`, codes `Xplr` and `Sjxe`. The FLAC, Ogg and Opus codecs of JUCE are not built

### TASK-PRM-001: Describe the JX-10 parameters
- **Tier**: L
- **Status**: Done
- **Description**: `data/jx10-vecoven3.json`, its embedding, its reading and its checks.
- **Requirement refs**: RQ-PRM-001 to RQ-PRM-006
- **ADR refs**: ADR-PRM-001 (DEC-PRM-001 to DEC-PRM-005)
- **Acceptance Criteria**:
  - Given the file, When it is compared with the rows of the fact index, Then the 44 Tone and 33 Patch parameters have the same numbers.
  - Given a file with a repeated number, a missing field or a value above 127, When it is read, Then it is refused with the name of the entry.
  - Given a received value between two steps, When it is read, Then the lower step is selected.
  - Given the raw values of RQ-PRM-006, When they are shown, Then the texts are those of the JX-10 scales.
- **Dependencies**: TASK-BLD-001
- **Assignee**: AI
- **Verification**: 5 scenarios for the descriptions, 1 against the fact index: 44 Tone and 33 Patch SysEx numbers and 44 control numbers are those of the source documents. With the stub, all 6 failed; then 6 of 6 passed, 0 skipped. 20 faulty files refused with the name of the entry. The displayed scales follow the manual, but their rounding is not checked on a JX-10.
- **Assumptions**: None

### TASK-SYX-001: Convert parameter and program messages
- **Tier**: M
- **Status**: Done
- **Description**: IPR and PGR messages in both directions, separation of a byte stream, refusal of unsupported messages.
- **Requirement refs**: RQ-SYX-001, RQ-SYX-002, RQ-SYX-005, RQ-SYX-008, RQ-SYX-009
- **ADR refs**: ADR-BLD-001 (DEC-BLD-003)
- **Acceptance Criteria**: Given the examples of the requirements, When they are converted, Then the bytes and the values are those stated.
- **Dependencies**: TASK-PRM-001
- **Assignee**: AI
- **Verification**: 5 scenarios on the examples of the requirements: IPR and PGR messages in both directions, 10 or 11 bytes accepted, reasons in the order format, length, value, separation of a stream. With the stub, 5 failed; then 5 of 5 passed, 0 skipped. Not tried on a JX-10.
- **Assumptions**: None

### TASK-SYX-002: Convert whole Tones and Patches
- **Tier**: M
- **Status**: Done
- **Description**: APR messages of Tones and Patches, Tones of a bulk dump, check on all the supplied patch files.
- **Requirement refs**: RQ-SYX-003, RQ-SYX-004, RQ-SYX-006, RQ-SYX-007, RQ-SYX-010
- **ADR refs**: ADR-BLD-001 (DEC-BLD-003)
- **Acceptance Criteria**: Given all the files of `agnos-process/0.facts/patches/`, When each one is decoded then encoded, Then those in format `24` are identical and the others are refused with a reason.
- **Dependencies**: TASK-SYX-001
- **Assignee**: AI
- **Verification**: 5 scenarios; with the stub, 5 failed, then 5 of 5 passed, 0 skipped. Over the 113 supplied SysEx files: the 4 in format 24 are identical once decoded and encoded, the 109 others are refused for their format, no crash. No real Patch message nor bulk dump is available: both are tested on messages built from the documentation.
- **Assumptions**: None

### TASK-BLD-003: Compile with GCC on Linux
- **Tier**: M
- **Status**: Done
- **Description**: Both presets compile, link and pass their tests with GCC on Linux, for development in the cloud. Linux is not a target of the product.
- **Requirement refs**: RQ-BLD-002, RQ-BLD-003, RQ-BLD-005
- **ADR refs**: ADR-BLD-001 (DEC-BLD-003, DEC-BLD-004)
- **Acceptance Criteria**: Given a Linux computer with GCC and the packages that JUCE lists, When the presets `core` and `plugin` are built and tested, Then there is no warning and every test passes.
- **Dependencies**: TASK-BLD-002
- **Assignee**: AI
- **Verification**: GCC 13.3, Ubuntu 24.04: `plugin` 280 of 280 tests passed under Xvfb, `core` 166 of 166 in a clean copy, 0 skipped. No new test: the existing ones are the check. Not rebuilt with MSVC. The VST3 plugin and the program were linked, not run.
- **Assumptions**: Archives given to the linker as a group, on Linux only, since the code of JUCE is linked before the layers that need it.

### TASK-BLD-004: Gather the Linux checks
- **Tier**: M
- **Status**: Done
- **Description**: The temporary commands of a cloud session become the project skill `linux-checks`: test suites, clean copy check, captures of the program and of the mockup, images side by side. Asked by the owner on 2026-12-24.
- **Requirement refs**: RQ-BLD-001, RQ-BLD-002, RQ-BLD-003, RQ-DSN-001
- **ADR refs**: ADR-BLD-001
- **Acceptance Criteria**:
  - Given a Linux computer with both presets built, When each command of the skill runs, Then it does its check or writes its image, and gives an exit code other than 0 on a failure.
  - Given a folder that is not empty and was not made by the command, When the clean copy is asked there, Then it is refused and nothing in it changes.
- **Dependencies**: TASK-BLD-003
- **Assignee**: AI
- **Verification**: Each command run once: `tests` 166 of 166 and 285 of 285, 0 skipped; `clean` 166 of 166, twice in the same folder; `window` identical to the pixel to the earlier capture; `mockup` and `beside` images written; folder `docs` refused, without change in Git. No automatic test: the script only calls the existing checks.
- **Assumptions**: A project skill rather than `tools/`, which holds compiled programs. The packages of JUCE stay to be installed by hand.

### TASK-BLD-005: Analyse the code with Cppcheck
- **Tier**: M
- **Status**: Done
- **Description**: Project skill `code-analysis`, which runs Cppcheck on the code of the project, and correction of its critical and major findings. Asked by the owner on 2026-12-25.
- **Requirement refs**: RQ-BLD-007
- **ADR refs**: ADR-BLD-001
- **Acceptance Criteria**: those of RQ-BLD-007; and, Given a computer without Cppcheck, When the skill runs, Then it says how to install it and fails.
- **Dependencies**: TASK-BLD-004
- **Assignee**: AI
- **Verification**: Cppcheck 2.13, 115 files of 115: 1 critical and 2 major findings, then 0 and 0. The three were wrong: read in the code, and `core` 174 of 174 passed with the address and undefined behaviour detectors of GCC. A copy with an unset variable and a null pointer: refused, exit code 1. Cppcheck hidden: message, exit code 2. Then `plugin` 292 of 292, `core` 174 of 174 in a clean copy, 0 skipped.
- **Assumptions**: Critical is the severity `error` of Cppcheck, major is `warning`. The 75 minor findings are left as they are. The headers of JUCE and Catch2 are not read, so a fault that depends on them is not seen. Not part of the continuous integration, since nobody asked for it.

### TASK-BLD-006: Add the release build script
- **Tier**: M
- **Status**: Done
- **Description**: `build-superjx-release-no-tests.bat`, at the root, builds the VST3 plugin and the standalone program on Windows. Asked by the owner on 2026-12-27.
- **Requirement refs**: RQ-BLD-002, RQ-BLD-008
- **ADR refs**: ADR-BLD-001 (DEC-BLD-001, DEC-BLD-002)
- **Acceptance Criteria**: those of RQ-BLD-008.
- **Dependencies**: TASK-BLD-002
- **Assignee**: AI
- **Verification**: Script run from another folder, then again in its final text: VST3 bundle and `SuperJX.exe` produced, paths shown, exit code 0. PATH without CMake: message, exit code 1. `build/plugin` keeps `SUPERJX_BUILD_TESTS=ON` and its 280 tests. Clean copy: `core` 204 of 204 passed, 0 skipped. No automatic test: the script only calls CMake. The program and the plugin were not started.
- **Assumptions**: The script waits for a key at its end, so that a double-click shows the result.

### TASK-PRM-002: Correct the split point numbering
- **Tier**: M
- **Status**: Done
- **Description**: The split points have the numbers of the JX-10, 21 less than those of MIDI, in the description, on the display and in the starting sound. Defect found by the trial of TASK-GUI-005; approved by the owner on 2026-12-27.
- **Requirement refs**: RQ-PRM-003, RQ-PRM-006, RQ-MID-014, RQ-STA-008, RQ-DAW-003
- **ADR refs**: ADR-PRM-001 (DEC-PRM-005, DEC-PRM-006)
- **Acceptance Criteria**:
  - Given the Patch I-H2 of the owner's JX-10, When its split points 7 and 38 are received, Then `E1` and `B3` are shown.
  - Given the starting sound, When its split points are read, Then they are still C4 and B3, hence 39 and 38.
  - Given a split point chosen in the window, When it is sent to the JX-10, Then its display gives the same note.
- **Dependencies**: TASK-PRM-001, TASK-GUI-005
- **Assignee**: AI, except the reading on the JX-10
- **Verification**: 3 tests failed before the code; then `plugin` 361 of 361, clean copy of `core` 204 of 204, none skipped. In a first run beside another build, the test of the 5 ms delay failed; alone, it passed 5 times of 5. On the JX-10 of the owner: 44 and 31 sent from the window are read F4 and E3; I-H2 chosen again gives 7 and 38 in the window, whose texts E1 and B3 are proved by `ParameterSetTests.cpp`.
- **Assumptions**: The range keeps the notes of the MKS-70, A0 to C8, wider than the E1 to G7 of the keyboard of the JX-10 (FACT-VEC-067): what the JX-10 does with a note outside its keyboard is not known. A project saved by an earlier build keeps its numbers, now read as other notes. For the same reason, two lines of `tests/plugin/host_parameters.txt` change (RQ-DAW-003): no version is published.

### TASK-PRM-003: Correct the DCO waveform values
- **Tier**: M
- **Status**: Done
- **Description**: The values `20H` and `60H` of the waveform of both DCOs are Square and Saw, not the reverse, in the description, on the keys, in the host and in the starting sound. Defect found by the owner, who approved the task on 2026-12-28.
- **Requirement refs**: RQ-PRM-002, RQ-GUI-003, RQ-GUI-020, RQ-MID-014, RQ-DAW-003
- **ADR refs**: ADR-PRM-001 (DEC-PRM-001, DEC-PRM-006)
- **Acceptance Criteria**:
  - Given the waveform of either DCO, When its value is `20H` or `60H`, Then Square or Saw is shown.
  - Given the JX-8P files of SAWTONE, SAWBASS and O.B.SAWS, When the bytes `0CH` and `11H` of their Tone are shown, Then both their DCOs are Saw.
  - Given the starting sound, When its waveforms are read, Then they are still Saw, hence `60H`.
  - Given SAW chosen in the window, When it is sent to the JX-10, Then its display gives SAWT.
- **Dependencies**: TASK-PRM-001
- **Assignee**: AI, except the reading on the JX-10
- **Verification**: 5 tests failed before the data; the one on the JX-8P files, corrected since, was seen failing again on the old data ("Square" instead of "Saw"). Then `plugin` 363 of 363, clean copy of `core` 206 of 206, none skipped. On the JX-10 of the owner (2026-12-28), SAW and SQUARE chosen in the window are read SAWT and SQUA. The picture of the README still shows the old order of the keys.
- **Assumptions**: The keys follow the order of the values: Noise, Square, Pulse, Saw. A saved project keeps its values and its sound; only the names shown change. Four lines of `tests/plugin/host_parameters.txt` change (RQ-DAW-003): no version is published.
