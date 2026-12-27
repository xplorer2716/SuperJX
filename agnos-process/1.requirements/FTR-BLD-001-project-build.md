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
- **Statement**: The build SHALL produce a VST3 plugin and a standalone application, for Windows and macOS, from the same source code.
- **Rationale**: Deliverables of specification section 2. A macOS build needs a macOS machine or a build service: only Windows can be verified on the development machine.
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
