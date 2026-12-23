# Project rules

Rules of this project, added to the AGNOS process.

## Source facts (FTR-IDX-001, ADR-IDX-001)

- `agnos-process/0.facts/` holds the source documents. Each piece of information has a permanent identifier
  `FACT-<TRI>-<NNN>`, where `<TRI>` is its source, not a functional area.
- **Search before reading.** Look for information with the `facts-search` skill before opening a file of `0.facts/`.
- **Cite the facts used.** A requirement, decision, task or code element that rests on a source document cites its
  `FACT` identifiers: in the `Rationale` or `Dependencies` field of an artifact, in a comment in code. A `FACT`
  identifier adds to the requirement identifier and never replaces it.
- **Check OCR facts** on the source page before using a value.
- **Contradictions** between facts are settled by a requirement or a decision that cites them all.
- **Rebuild the index** with the `facts-index` skill when a file of `0.facts/` changes. Never edit the index by hand.
- `FACT` identifiers are not listed in `process.idx.md`.

## Xplorer editor as a reference (RQ-IDX-014, DEC-IDX-010)

- `agnos-process/0.facts/softwares/XplorerEditor/` is an unchanged copy: never edit it nor compile it.
- **Its facts say how an editor can be made**, never how the JX-10 behaves: a JX-10 value cites a JX-10 source.
- **No Xplorer namespace in SuperJX.** Reused code goes into SuperJX's own namespaces: never `xplorer`, `midiapp`,
  `common::midi` or `xpl`, nor include paths of these names.
- **Reused code cites its origin** (`FACT-XPC-NNN`) and the SuperJX requirement it fulfils; Xplorer's own `RQ-`, `ADR-`
  and `DEC-` identifiers are not copied.
