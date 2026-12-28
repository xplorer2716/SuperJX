# FTR-BLD-001: Project build

## Overview
Structure and build of SuperJX: a VST3 plugin and a standalone application made from the same layers, which can be
tested without a screen, a DAW or a synthesizer. Source: `spec_jx10_editor_vst3.md` sections 2, 5 and 8.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: Developers and AI agents; every other feature

---

## Functional Requirements

### RQ-BLD-001: Dependency retrieval at fixed versions
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the project is configured on a machine that has only a C++ compiler, CMake and Git, the build SHALL obtain every other dependency at the exact version declared in the repository.
- **Rationale**: Anyone can rebuild the same program without a manual installation.
- **Priority**: Must
- **Acceptance Criteria**: Given a new clone, When the documented configure and build commands run, Then the build succeeds without any other manual step.
- **Dependencies**: None

### RQ-BLD-002: Plugin and standalone deliverables
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The build SHALL produce a VST3 plugin and a standalone application, for Windows, macOS and Linux, from the same source code.
- **Rationale**: Deliverables of specification section 2. Linux added on 2026-12-28 with the deliveries of FTR-CIN-001. Only Windows can be verified on the development machine: macOS and Linux are verified by the continuous integration.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a complete build, When it ends, Then the VST3 bundle and the standalone program exist.
  - Given the standalone program, When it is started, Then its window opens and closes without error.
- **Dependencies**: RQ-BLD-001

### RQ-BLD-003: Test execution without user interface
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the plugin target is disabled, the build SHALL compile the layers below the user interface and run their tests.
- **Rationale**: Protocol and model are verified without a screen, a DAW or a synthesizer (specification N4).
- **Priority**: Must
- **Acceptance Criteria**: Given the plugin target disabled, When the test command runs, Then all the tests of the lower layers run and none needs a MIDI device.
- **Dependencies**: RQ-BLD-001

### RQ-BLD-008: Deliverable build by one Windows script
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the build script at the root of the project is started on Windows, the script SHALL build the VST3 plugin and the standalone program in Release without the tests, and leave the folders of the presets unchanged.
- **Rationale**: Asked by the owner on 2026-12-27, to try the program and the plugin without typing the commands of CMake. In the folder of a preset, the choice "without the tests" would stay and remove them from the next check.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given any current folder, When the script ends without error, Then the VST3 bundle and the standalone program exist, their paths are shown and the exit code is 0.
  - Given a computer whose PATH has no CMake, When the script is started, Then it says so and its exit code is 1.
  - Given the `plugin` preset already configured, When the script ends, Then its tests are still in it.
- **Dependencies**: RQ-BLD-001, RQ-BLD-002

### RQ-BLD-009: Version derivation from the commit
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a program is built by the continuous integration, the build SHALL derive its version from the UTC committer date of the commit and from the branch, in the three forms of the table below.

| Form | Example | Used by |
|---|---|---|
| Numeric | `2026.12.28.1740` | CMake, plugin version given to the host, numeric fields of the Windows files, macOS bundles |
| Display | `2026.12.28-1740` | Release tag and title, archive names |
| Full | `2026.12.28-1740-preprod` | About window, product version of the Windows files, component inventory |

The full form ends with `-preprod` for `dev`, `-canary` for another branch or a pull request, `-local` for a build made by hand, and with nothing for `main` or a release tag.

- **Rationale**: Asked by the owner on 2026-12-28: same version numbers as Xplorer (FACT-XPR-020 to FACT-XPR-023). Several workflows build the same commit at the same time and must find the same number without a shared counter. It replaces the semantic version `0.1.0`, which nothing increased. A Windows version field holds 16 bits, hence the numeric form.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a commit of 2026-08-09 at 07:05 UTC on `dev`, When its version is derived, Then the forms are `2026.8.9.705`, `2026.08.09-0705` and `2026.08.09-0705-preprod`.
  - Given the same instant written in three time zones, When the version is derived, Then it is the same.
  - Given a release tag, a feature branch and a pull request, When the version is derived, Then the full form has no ending, `-canary` and `-canary`.
  - Given a build by hand without a version, When it ends, Then the full form is `0.0.0.0-local`.
  - Given the files of the build, When a product version written by hand is searched, Then there is none.
- **Dependencies**: RQ-BLD-001, RQ-BLD-002

### RQ-BLD-010: Version identity of the deliverables
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The VST3 plugin and the standalone program SHALL carry the version of RQ-BLD-009: the full form in their About window and in the product version of their Windows files, the numeric form where only numbers are accepted.
- **Rationale**: A bug report must name one build. JUCE writes the numeric form in both text fields of a Windows file, so a pre-release could not be told from a release (Xplorer, `juce/app/XplorerVersion.rc.in`, commit 3345327).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a Windows build of `dev`, When the properties of `SuperJX.exe` and of the binary of `SuperJX.vst3` are read, Then the file version is the numeric form and the product version the full form.
  - Given another value in one of them, When the continuous integration builds, Then it fails and shows both values.
- **Dependencies**: RQ-BLD-009, RQ-GUI-022

### RQ-BLD-011: Component inventory of the program
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN SuperJX is built, the build SHALL generate an inventory of its third-party components in the format SPDX 2.3 JSON, with their name, version, licence and website, and place it inside the plugin and the program.
- **Rationale**: Read by the window of RQ-GUI-023, as in Xplorer (FACT-XPR-025, FACT-XPR-026). The versions of the downloaded components come from the build files, so they cannot be out of date. The list itself is kept by hand: no generator sees what CMake downloads.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the inventory, When it is compared with the first two tables of `DEPENDENCIES.md`, Then it has the same components, versions and licences.
  - Given the components included in JUCE, When the inventory is read, Then those of `DEPENDENCIES.md` are in it.
  - Given the same commit built twice by the continuous integration, When both inventories are compared, Then they are identical.
- **Dependencies**: RQ-BLD-006, RQ-BLD-009

### RQ-BLD-012: Icon of the program
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The standalone program SHALL show the icon of SuperJX in its file, in its window and in the task bar, on Windows, macOS and Linux.
- **Rationale**: SuperJX has no icon, and a Linux AppImage cannot be made without one. Xplorer has one for its three systems (FACT-XPR-031, FACT-XPR-032). The drawing is new, in the look of the window, and approved by the owner.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given a Windows build, When the icon of `SuperJX.exe` is extracted, Then it is that of SuperJX.
  - Given the icon at 16, 32 and 256 pixels, When it is looked at, Then it is recognised.
- **Dependencies**: RQ-BLD-002, RQ-DSN-003, ADR-DSN-001

### RQ-BLD-013: Start without an installed runtime
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The plugin and the program SHALL start on Windows without any installation of the Microsoft C++ runtime, in Release and in Debug.
- **Rationale**: The Debug runtime exists only with Visual Studio and may not be distributed, whereas Debug programs are delivered (FACT-XPR-029).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given both deliverables in each configuration, When the libraries that they import are listed, Then none is `MSVCP140`, `VCRUNTIME140` or `ucrtbase`, with or without the ending `D`.
- **Dependencies**: RQ-BLD-002, RQ-CIN-008

---

## Non-Functional Requirements

### RQ-BLD-004: Dependency direction between layers
- **Category**: Non-Functional
- **NFR Type**: Maintainability
- **EARS Type**: Ubiquitous
- **Statement**: Each layer SHALL depend only on lower layers, and only the plugin and the MIDI device adapter SHALL include JUCE user interface, audio or plugin headers.
- **Metric**: 0 forbidden dependency or include
- **Measurement Method**: Build of each layer library linked only to its declared dependencies, and an automated test that reads the includes
- **Priority**: Must
- **Acceptance Criteria**: Given a lower layer that includes a header of an upper one, When the tests run, Then one fails and names the file.
- **Dependencies**: RQ-BLD-003

### RQ-BLD-005: Compiler warning count
- **Category**: Non-Functional
- **NFR Type**: Maintainability
- **EARS Type**: Ubiquitous
- **Statement**: The source code of SuperJX SHALL compile without warning at the strict level of each compiler.
- **Metric**: 0 warning, dependencies excluded
- **Measurement Method**: Build with the warnings treated as errors
- **Priority**: Must
- **Acceptance Criteria**: Given a source file with an unused variable, When it is compiled, Then the build fails.
- **Dependencies**: None

### RQ-BLD-006: Licence compatibility of dependencies
- **Category**: Non-Functional
- **NFR Type**: Compliance
- **EARS Type**: Ubiquitous
- **Statement**: Each dependency distributed with SuperJX SHALL have a licence compatible with AGPL-3.0, declared in the repository.
- **Metric**: 100 % of the distributed dependencies listed with their version and licence
- **Measurement Method**: Review of the list against the versions declared in the build. Known on 2026-12-23: JUCE 9.0.7 (AGPL-3.0 or commercial), VST3 SDK 3.8.0 included in JUCE (MIT), Catch2 3.16.1 for the tests only (BSL-1.0), Arimo (OFL-1.1) and the 14-segment character table (MIT) for the user interface
- **Priority**: Must
- **Acceptance Criteria**: Given the list of dependencies, When it is compared with the build files, Then each dependency is in it with the same version and a compatible licence.
- **Dependencies**: RQ-BLD-001

### RQ-BLD-007: Static analysis finding count
- **Category**: Non-Functional
- **NFR Type**: Maintainability
- **EARS Type**: Ubiquitous
- **Statement**: The source code of SuperJX SHALL have no critical nor major finding of static analysis without a written justification.
- **Metric**: 0 finding of severity `error` (critical) or `warning` (major) of Cppcheck, dependencies excluded, at its deepest level
- **Measurement Method**: Analysis of `src`, `tools` and `tests` with Cppcheck, asked by the owner on 2026-12-25. Its other severities (style, performance, portability, information) are shown on request and block nothing.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given the source code, When it is analysed, Then every file is analysed and there is no critical nor major finding.
  - Given a function that reads a variable without a value, When it is analysed, Then the analysis fails and gives the file, the line and the reason.
  - Given a finding that is wrong, When it is silenced, Then this is done at its line, for this finding only, with the reason.
- **Dependencies**: RQ-BLD-005
