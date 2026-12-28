# ADR-BLD-002: Product version

## Status
Accepted

## Context
Each build must carry a version derived from its commit (RQ-BLD-009), readable in the program and in its files (RQ-BLD-010),
with an inventory of its components (RQ-BLD-011), an icon (RQ-BLD-012) and no runtime to install (RQ-BLD-013). Today,
`CMakeLists.txt` holds `0.1.0`, which nothing changes. The Xplorer editor (same owner, AGPL-3.0) solved it; its build files are not in the
copy of `0.facts/`, so they are cited by path, in `XplorerEditor` at commit 3345327.

| Taken from Xplorer | Where |
|---|---|
| Derivation and its tests | `.github/actions/resolve-version/` |
| Version given to CMake by its command line | `juce/CMakeLists.txt` |
| Version fields of the Windows files | `juce/app/XplorerVersion.rc.in` |
| Inventory made from a template | `juce/app/sbom/xplorer.sbom.spdx.json.in` |

## Decision

### DEC-BLD-007: Shell script for the version derivation
- **Statement**: The continuous integration SHALL use one shell script, which reads only the committer date and the reference of the commit, for computing the three forms of the version.
- **Rationale**: A pure function of the commit gives the same result in each workflow and in a second run (RQ-BLD-009). It is adapted from Xplorer with its tests, which CTest runs where Bash exists.

### DEC-BLD-008: CMake cache variables for the version
- **Statement**: The build SHALL use the cache variables `SUPERJX_VERSION_NUMERIC`, `SUPERJX_VERSION_FULL` and `SUPERJX_VERSION_TIMESTAMP`, with the local values `0.0.0.0`, `0.0.0.0-local` and the start of 1970, for receiving the version.
- **Rationale**: No file then holds a version, and a build by hand says that it is one. The full form reaches the code in one generated source file, read by the plugin and the program alike. JUCE writes the numeric form in the command line of each file, so a new version compiles all of them again: without effect on a delivery, always built from nothing. JUCE packs only the first three numbers in its hexadecimal version code: they fit (`_juce_version_code`, JUCE 9.0.7).

### DEC-BLD-009: Resource file for the Windows version
- **Statement**: The build SHALL use the macro `JUCE_USER_DEFINED_RC_FILE` with a generated resource file for writing the full form in the product version of the VST3 plugin and of the program.
- **Rationale**: JUCE builds one resource library for all the formats of a plugin and reads this macro there (`_juce_add_resources_rc`), so one file serves both. It replaces the version block only, not the icon. The continuous integration reads the result in both files (RQ-BLD-010).

### DEC-BLD-010: SPDX template filled by CMake
- **Statement**: The build SHALL use an SPDX 2.3 template filled by `configure_file` and embedded as binary data for the inventory of the components.
- **Rationale**: The versions come from the variables that download the components, the list from hand, checked by a test against `DEPENDENCIES.md` (RQ-BLD-011, RQ-BLD-006). Embedded, it follows the plugin wherever a host loads it.

### DEC-BLD-011: Static C++ runtime on Windows
- **Statement**: The build SHALL use `CMAKE_MSVC_RUNTIME_LIBRARY` with the static runtime, set before the dependencies are obtained, for all the targets.
- **Rationale**: Set on one target only, it would not link with JUCE and Catch2 (RQ-BLD-013). The files grow by a few hundred kilobytes.

### DEC-BLD-012: One vector drawing for the icon
- **Statement**: The program SHALL use one SVG drawing, with the PNG made from it, as its only icon, for the three systems.
- **Rationale**: JUCE makes the `.ico` and `.icns` files from it, and the AppImage takes the PNG. It shows the J and the X of the wordmark, taller and lit as the display, above two bars in the colours of LOWER [B] and UPPER [A]. The colours are those of the tokens of the window; the drawing is an asset, as the typeface (RQ-BLD-012).

## Consequences
- **Easier**: naming a build in a bug report; building the same version again.
- **Harder**: the size of a change can no longer be read in the version, as with Semantic Versioning: `CHANGELOG.md` says it.
- **Constrained**: two commits of the same minute on the same branch would have the same version. `AGENTS.md`, `CONTRIBUTING.md` and `CHANGELOG.md` must leave Semantic Versioning.

## Alternatives Considered
- **Semantic Versioning, with a tag by hand**: the rule written in `AGENTS.md`, but someone must decide each number, and pre-releases need another scheme. The owner asked for the system of Xplorer.
- **Number of the GitHub run**: differs in each workflow of the same commit.
- **Version read from Git by CMake**: a build by hand would look like a delivery, and an archive of the sources has no history.
- **Dependency list exported by GitHub**: does not see what CMake downloads, hence not JUCE.

## Diagram

```mermaid
classDiagram
    class Version {
        numeric
        display
        full
        timestamp
    }
    class Commit {
        committer date
        reference
    }
    class Files["Plugin and program"] {
        numeric version
        product version
    }
    class Inventory["Inventory (SPDX)"] {
        components
    }
    class About["About window"]
    Version --> Commit : derived from
    Files --> Version : numeric, full
    Inventory --> Version : full, timestamp
    About --> Version : full
    About --> Inventory : reads
```

```mermaid
sequenceDiagram
    participant CI as Workflow
    participant S as resolve-version.sh
    participant C as CMake
    participant P as Plugin and program
    CI->>S: commit and reference
    S-->>CI: numeric, display, full, timestamp
    CI->>C: configure with numeric, full, timestamp
    C->>C: resource file, version source, inventory
    C->>P: build
    CI->>P: read the version fields (Windows)
    P-->>CI: numeric and full, or failure
```
