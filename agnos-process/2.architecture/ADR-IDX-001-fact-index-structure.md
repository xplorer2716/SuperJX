# ADR-IDX-001: Fact index structure

## Status
Accepted

## Context
Agents need the information of `agnos-process/0.facts/` (44 MB, 223 files) without re-reading it, with permanent
identifiers (FTR-IDX-001: RQ-IDX-001 to RQ-IDX-015). The formats differ: text PDF, scanned PDF, HTML, ODS, C#,
SysEx, images, binaries. A trial run on 2026-12-23 gave these results:

| Trial | Result |
|---|---|
| Text of the 3 scanned PDFs (108 pages) | None: OCR is required |
| Tesseract 5.5.0 run twice on 4 pages, 300 dpi | Same text both times, about 2 to 4 s per page; MIDI chart marks partly wrong |
| markitdown on the Vecoven manual | Tables broken into partial cells |
| PyMuPDF on the same manual | Readable layout, columns kept |
| markitdown on the HTML page | Clean tables |
| tree-sitter on the 22 C# files | All parsed without error |
| SQLite FTS5 in Python 3.14 | Available in the standard library |

## Decision

### DEC-IDX-001: JSON Lines registry for facts
- **Statement**: The generator SHALL use one version-controlled JSON Lines file, `agnos-process/0.facts/_index/facts.jsonl`, for storing every fact with its identifier, key, source, position, text and status.
- **Rationale**: One sorted line per fact gives readable diffs and byte comparison (RQ-IDX-010); the previous file is the memory of the assigned identifiers (RQ-IDX-002).

### DEC-IDX-002: SQLite FTS5 cache for search
- **Statement**: The search SHALL use an SQLite FTS5 database rebuilt from the registry when its hash changes, for ranked keyword queries.
- **Rationale**: Fast and in the Python standard library, so searching needs no installation (RQ-IDX-007, RQ-IDX-011). A binary database is not versioned: it would conflict on merge and is always rebuildable.

### DEC-IDX-003: Source-based trigram for fact identifiers
- **Statement**: The generator SHALL use the trigram declared for each source in `_index/sources.json` for building fact identifiers.
- **Rationale**: The source is known without interpretation, whereas a theme would need judgment and could change. The same file rejects undeclared documents (RQ-IDX-008).

### DEC-IDX-004: Structural key for identifier matching
- **Statement**: The generator SHALL use a key made of the source path and the structural position (page and heading, row label, qualified symbol) for matching a fact with its earlier identifier.
- **Rationale**: A corrected text keeps its identifier; a new key takes the next free number; a missing key becomes retired (RQ-IDX-002).

### DEC-IDX-005: Dedicated extractor for each format
- **Statement**: The generator SHALL use one extractor per format for obtaining facts: PyMuPDF for text PDF, Tesseract for scanned PDF and photographs, markitdown for HTML, odfpy for ODS, tree-sitter for code, a decoder for SysEx, the plain text for YAML and generated tables, an inventory entry for other files.
- **Rationale**: Each tool was the best one in the trial for its format; a new format adds an extractor without changing the others.

### DEC-IDX-006: Page-based text files for conversions
- **Statement**: The generator SHALL use version-controlled text files under `_index/text/`, tagged with the source hash and the tool version, for keeping OCR and conversion results.
- **Rationale**: The index can be rebuilt without Tesseract or markitdown (RQ-IDX-004); the page numbers give the positions (RQ-IDX-003).

### DEC-IDX-007: Project skills for index access
- **Statement**: The project SHALL expose the generator and the search through two skills, `.claude/skills/facts-index` and `.claude/skills/facts-search`, for use by every agent.
- **Rationale**: Skills are loaded on demand and shared through the repository. The generator's libraries are pinned in a `requirements.txt` and installed in a local virtual environment.

### DEC-IDX-008: Line-based splitter for Markdown
- **Statement**: The generator SHALL use its own line-based splitter for obtaining the sections and the identified list items of Markdown files (RQ-IDX-012).
- **Rationale**: Titles and list items start a line, so no library is needed; code blocks are skipped.

### DEC-IDX-009: One language profile per programming language
- **Statement**: The code extractor SHALL use one language profile, holding the tree-sitter grammar and the names of its declaration nodes, for each programming language (RQ-IDX-005, RQ-IDX-013).
- **Rationale**: The walk, the comments and the line ranges are the same for C#, C++ and Python; on the 189 C++ files of Xplorer, the parse errors met in the 9 production files concerned lie inside expressions and hide no declaration.

### DEC-IDX-010: Partial copy of the Xplorer repository
- **Statement**: The project SHALL use a partial copy of `XplorerEditor` at a fixed commit, under `agnos-process/0.facts/softwares/XplorerEditor/`, for indexing it (RQ-IDX-014).
- **Rationale**: A copy keeps the index reproducible from a single clone, unlike a submodule; the licence is the same (AGPL-3.0). The vacuum fluorescent display is kept, since the JX-10 also has one; the other parts specific to the look of the Xpander are left out, since they would only add noise.

### DEC-IDX-011: Reference mark on declared sources
- **Statement**: The search SHALL use a `reference` mark in `_index/sources.json` for separating the reference projects from the JX-10 sources (RQ-IDX-015).
- **Rationale**: The mark is declared once per source and needs no change in the registry; a lower rank was rejected, since it would still mix facts of two synthesizers.

## Consequences
- **Easier**: finding and citing a value; tracing a code constant back to its document page.
- **Harder**: adding a document requires declaring its source and running the generator.
- **Constrained**: OCR facts must be checked on the source page before use (RQ-IDX-009). The index reports what each source says and does not settle contradictions: a requirement or a decision does.
- `FACT` is not an AGNOS artifact type: it is declared in `agnos-process/project-rules.md`, and `agnos-index` does not list it.

## Alternatives Considered
- **One Markdown index file**: readable but heavy to load and without ranking.
- **Versioned SQLite database only**: no usable diff, and its bytes vary between versions.
- **Vector embeddings**: not deterministic across model versions, and weak on exact values such as `F0 41 36`.
- **markitdown for every document**: breaks the tables of the main manual and does not read scans.
- **Numbering by content hash**: stable without a registry, but a corrected OCR text would change its identifier.

## Diagram

```mermaid
classDiagram
    class Source {
        trigram
        path pattern
        extractor
        reference
    }
    class SourceFile {
        path
        sha256
    }
    class IntermediateText {
        source sha256
        tool version
        pages
    }
    class Fact {
        id
        key
        position
        text
        ocr
        status
    }
    class SearchCache {
        registry sha256
    }
    Source "1" --> "1..*" SourceFile : declares
    SourceFile "1" --> "0..1" IntermediateText : converted to
    SourceFile "1" --> "1..*" Fact : provides
    SearchCache "1" --> "*" Fact : indexes
```

```mermaid
sequenceDiagram
    participant Agent
    participant Generator as facts-index
    participant Text as _index/text
    participant Registry as facts.jsonl
    participant Search as facts-search
    Agent->>Generator: run
    Generator->>Generator: match files with sources.json
    Generator->>Text: reuse if hash unchanged, else convert
    Generator->>Registry: read earlier keys and identifiers
    Generator->>Registry: write sorted facts
    Agent->>Search: keywords or FACT id
    Search->>Registry: compare hash, rebuild cache if needed
    Search-->>Agent: ranked facts with source and position
```
