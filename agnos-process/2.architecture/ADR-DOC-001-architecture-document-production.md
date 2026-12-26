# ADR-DOC-001: Architecture document production

## Status
Accepted

## Context
The architecture document (RQ-DOC-004 to RQ-DOC-006) describes about 14 000 lines of C++ and cites more than 200
identifiers. Written by hand only, its arrows and its table would be wrong after a few changes. The owner asked for Mermaid
with ELK and matplotlib, for a check kept in the project, and for tree-sitter to read the code (2026-12-26). The project
already reads C++ with tree-sitter for its fact index (DEC-IDX-005, DEC-IDX-009).

## Decision

### DEC-DOC-001: Mermaid text for the scenarios
- **Statement**: The document SHALL use Mermaid blocks for the sequence, state and small structure diagrams (RQ-DOC-005).
- **Rationale**: GitHub draws them by itself, as in the ADRs, and a change is readable in Git. A scenario tells an order that no tool can read in the code: it is written by hand.

### DEC-DOC-002: Tree-sitter model of the source code
- **Statement**: The tools SHALL use one model of the source code, read by tree-sitter with the C++ profile of the fact index, for the relations, the names and the cited identifiers (RQ-DOC-007, RQ-DOC-008).
- **Rationale**: Types, base classes, members, includes and comments are nodes of the syntax tree, whereas a regular expression would mistake them. No build is needed. The profile and the versions of the libraries are those of the skill `facts-index`.

### DEC-DOC-003: ELK layout drawn by matplotlib
- **Statement**: The tools SHALL use ELK to place the boxes and the arrows of a dense static view, and matplotlib to draw them in an SVG file of `docs/images/architecture/` (RQ-DOC-007).
- **Rationale**: ELK places nested groups and routes arrows at right angles, which the layout of Mermaid does badly with tens of classes. The list of the classes of each view is data, their relations come from DEC-DOC-002. SVG stays sharp, and gives the same bytes at each run once its date and its random identifiers are fixed.

### DEC-DOC-004: Project skill for the document tools
- **Statement**: The project SHALL hold the tools and their procedure in one skill, `architecture-doc`, for drawing, writing the table and checking.
- **Rationale**: Same choice as DEC-IDX-007 and as the skill `linux-checks`. The libraries are installed in the folder of the skill, not in Git: neither the build nor the program needs them.

### DEC-DOC-005: Traceability table written by a tool
- **Statement**: The tools SHALL use the identifiers of the comments, of the test tags and of the ADRs to write the traceability table between two marks of the document (RQ-DOC-006, RQ-DOC-008).
- **Rationale**: Each row is then proved by its files. An ADR, not the code, says which decision answers a requirement; the ADR itself is given if none of its decisions cites it.

## Consequences
- **Easier**: seeing what a change broke in the document; finding a requirement without code or without test.
- **Harder**: a new class appears in a view only once it is added to the list of this view.
- **Constrained**: the tools need Python, Node.js and a network connection at their first use. The scenarios are checked for their names, for the owner of the first function of a message and for their syntax only: their order must be read again by a person or an agent after a change.

## Alternatives Considered
- **Mermaid for all the diagrams**: one tool only, but the views of tens of classes are hard to read; the owner chose ELK.
- **Doxygen with Graphviz**: draws every class, not the chosen ones, and knows no identifier of the process.
- **libclang**: exact types, but needs a configured build with JUCE.
- **Regular expressions**: no library, but wrong on templates, nested classes and comments.

## Diagram

```mermaid
classDiagram
    class CodeModel {
        types, relations
        includes
        cited identifiers
    }
    class CppProfile["C++ profile of facts-index"]
    class Views["views.json"] {
        groups of classes
    }
    class DrawViews {
        ELK layout
        matplotlib drawing
    }
    class Traceability {
        table of the features
        gaps
    }
    class CheckDocument
    class Document["docs/architecture.md"]
    CodeModel --> CppProfile
    DrawViews --> CodeModel
    DrawViews --> Views
    Traceability --> CodeModel
    CheckDocument --> CodeModel
    CheckDocument --> Traceability
    CheckDocument --> Document : reads
    Traceability --> Document : writes its table
```

```mermaid
sequenceDiagram
    actor Dev as Developer or agent
    participant D as draw_views.py
    participant M as Code model
    participant E as ELK (Node.js)
    participant T as traceability.py
    participant C as check_document.py
    Dev->>D: run after a change of the structure
    D->>M: read src with tree-sitter
    M-->>D: types and relations
    alt class of a view missing
        D-->>Dev: failure naming the class
    else
        D->>E: boxes and arrows
        E-->>D: places
        D-->>Dev: SVG files
    end
    Dev->>T: run
    T->>M: identifiers of each file
    T-->>Dev: table replaced in the document
    Dev->>C: run
    C-->>Dev: unknown names, table out of date, gaps
```
