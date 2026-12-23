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
- **Measurement Method**: Review of the list against the versions declared in the build. Known on 2026-12-23: JUCE 9.0.7 (AGPL-3.0 or commercial), VST3 SDK 3.8.0 included in JUCE (MIT), Catch2 3.16.1 for the tests only (BSL-1.0), Roboto Condensed (OFL-1.1) and the 16-segment character table (MIT) for the user interface
- **Priority**: Must
- **Acceptance Criteria**: Given the list of dependencies, When it is compared with the build files, Then each dependency is in it with the same version and a compatible licence.
- **Dependencies**: RQ-BLD-001
