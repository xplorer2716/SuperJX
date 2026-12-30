# ADR-DOC-002: User manual production

## Status
Accepted

## Context
The user manual (RQ-DOC-009) is written once and read by musicians as a PDF (RQ-DOC-010), made at each delivery on the computers of GitHub
(RQ-CIN-014) and at will by the owner. The owner asked for an editable format, then a conversion, and accepted Markdown with Pandoc and
Typst on 2026-12-29.

## Decision

### DEC-DOC-006: Markdown source with SVG drawings
- **Statement**: The manual SHALL use one Markdown file, `docs/manual/superjx-user-manual.md`, with its drawings in SVG beside it, for its source.
- **Rationale**: GitHub shows it as it is, drawings included. The drawings of the cables are text too: a change is readable. The pictures of the window are those of the program (RQ-DOC-002).

### DEC-DOC-007: Pandoc and Typst installed by pip
- **Statement**: The command of the manual SHALL use Pandoc to read the Markdown and Typst to lay out the pages, from the Python packages `pypandoc_binary` and `typst` at fixed versions, for the same result on the three systems.
- **Rationale**: Both packages bring their program: no other installation, neither a TeX distribution nor a browser. The versions are pinned in a `requirements.txt`, as for the other Python tools (DEC-IDX-007). The font is Arimo, already in the project (DEC-DSN-009), so that no font of the computer changes the pages. Both tools only serve to make the PDF: none is distributed.

### DEC-DOC-008: Manual made by each delivery workflow
- **Statement**: Each delivery workflow SHALL make the PDF before its archive, and the workflow of Linux in Release SHALL also add it alone to the release.
- **Rationale**: The workflows do not wait for each other (DEC-CIN-013): a file made by one of them would not be there for the others. The PDF takes a few seconds. One workflow only adds it to the release, so that the same name is written once.

## Consequences
- **Easier**: correcting a sentence of the manual; having the manual of the version that is run.
- **Harder**: the look of the pages is in a template of Typst, another language.
- **Constrained**: the delivery needs the packages of PyPI at each run. A new version of the tools can move the pages: they are looked at again.

## Alternatives Considered
- **LaTeX**: beautiful, but an installation of several hundred megabytes on each system.
- **Browser that prints HTML**: no installation where a browser is there, but its version changes the pages, and the page numbers of a table of contents are hard to have.
- **Word or LibreOffice**: easy to edit, but a change is not readable in Git, and the conversion needs the program.
- **PDF kept in Git**: simple, but it would soon differ from its source, and never has the right version.

## Diagram

```mermaid
classDiagram
    class Source["superjx-user-manual.md"] {
        chapters
    }
    class Drawings["SVG drawings"]
    class Window["superjx-window.jpg"]
    class Command["build_manual.py"] {
        version
        checks
    }
    class Template["manual.typ"] {
        cover, contents, pages
    }
    class Manual["PDF"]
    Source --> Drawings : shows
    Source --> Window : shows
    Command --> Source : reads
    Command --> Template : lays out with
    Command --> Manual : writes
```

```mermaid
sequenceDiagram
    participant W as Delivery workflow
    participant C as build_manual.py
    participant P as Pandoc
    participant T as Typst
    participant A as package-deployment
    participant R as GitHub release
    W->>C: version
    C->>P: Markdown
    P-->>C: Typst text
    C->>T: text, template, pictures, font
    T-->>C: PDF
    W->>A: programs and PDF
    A-->>W: archive
    W->>R: archive
    opt Linux in Release
        W->>R: PDF alone
    end
```
