# ADR-BLD-001: Project structure

## Status
Accepted

## Context
SuperJX must give a VST3 plugin and a standalone application (RQ-BLD-002) whose protocol and model are tested without
a screen, a DAW or a synthesizer (RQ-BLD-003, RQ-BLD-004), from fixed versions (RQ-BLD-001), with compatible licences
(RQ-BLD-006). The Xplorer editor has the same stack and layers that proved testable (FACT-XPA-034, FACT-XPA-039), but
it is a standalone application only. Two of its choices are not kept: JUCE 8.0.9 is outdated, and its generic
framework layer served several synthesizers, whereas SuperJX has one.

## Decision

### DEC-BLD-001: CMake with FetchContent for the build
- **Statement**: The build SHALL use CMake with FetchContent for obtaining JUCE and Catch2 at fixed tags.
- **Rationale**: One configure command is enough on a new machine (RQ-BLD-001); Xplorer builds this way on three systems (FACT-XPA-034).

### DEC-BLD-002: JUCE 9 for plugin and standalone targets
- **Statement**: The plugin SHALL use JUCE 9.0.7, with one `juce_add_plugin` target in the formats VST3 and Standalone, for producing both deliverables.
- **Rationale**: Latest release on 2026-12-23, with protections against invalid host input; its AGPL-3.0 licence and the MIT licence of its VST3 SDK are compatible (RQ-BLD-006).

### DEC-BLD-003: One static library per layer
- **Statement**: The source code SHALL use one static library per layer (`design`, `jx10`, `midi`, `editor`, `midi_juce`) under the plugin, for making a forbidden dependency fail at build (RQ-BLD-004).
- **Rationale**: `jx10` knows the synthesizer but no port, `midi` knows ports but no synthesizer, `editor` joins them; `design` holds the design tokens without code nor dependency (DEC-DSN-004). Only `midi_juce` and the plugin see the audio and user interface modules of JUCE.

### DEC-BLD-004: C++20 with warnings as errors
- **Statement**: The build SHALL use C++20 and treat the warnings of SuperJX code as errors, for keeping it portable between compilers (RQ-BLD-005).
- **Rationale**: Same rule as Xplorer. The dependencies are excluded, since their warnings cannot be corrected here.

### DEC-BLD-005: Namespace superjx for all the code
- **Statement**: The source code SHALL use the namespace `superjx`, with one nested namespace per layer, for keeping reused Xplorer code apart from its origin.
- **Rationale**: Project rule on Xplorer code (`agnos-process/project-rules.md`).

### DEC-BLD-006: Catch2 with CTest for tests
- **Statement**: The tests SHALL use Catch2 3.16.1 scenarios run by CTest, for writing the acceptance criteria as Given, When, Then.
- **Rationale**: `SCENARIO` keeps the Gherkin text and tags hold the requirement identifiers, as in Xplorer (FACT-XPT-172).

## Consequences
- **Easier**: testing the protocol in a few seconds; adding a user interface without changing the lower layers.
- **Harder**: a change through all the layers touches several libraries.
- **Constrained**: the first configure needs a network connection; macOS is not verified until a macOS machine or a build service is available.

## Alternatives Considered
- **Projucer projects**: not usable from a plain command line in the same way on both systems, and no fixed dependencies.
- **JUCE as a Git submodule**: also fixed, but asks for one more command and makes every clone heavier.
- **One single target**: quicker to write, but nothing would prevent the protocol from depending on the user interface.
- **Copy of the Xplorer framework layer**: abstract parameters and tones for several synthesizers, without use here.

## Diagram

```mermaid
classDiagram
    class plugin["plugin (VST3, Standalone)"]
    class midi_juce["midi_juce (device adapter)"]
    class editor["editor (Tones, Patch, transport)"]
    class midi["midi (ports, queue)"]
    class jx10["jx10 (parameters, messages)"]
    class design["design (tokens)"]
    plugin --> design
    plugin --> editor
    plugin --> midi_juce
    midi_juce --> midi
    editor --> midi
    editor --> jx10
```

```mermaid
sequenceDiagram
    participant Dev as Developer
    participant CMake
    participant Net as GitHub
    participant CTest
    Dev->>CMake: configure
    CMake->>Net: JUCE and Catch2 at fixed tags
    Dev->>CMake: build
    CMake->>CMake: jx10, midi, editor, tests
    CMake->>CMake: midi_juce, plugin (if enabled)
    Dev->>CTest: run
    CTest-->>Dev: scenarios with requirement identifiers
```
