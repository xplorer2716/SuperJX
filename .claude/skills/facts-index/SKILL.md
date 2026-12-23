---
name: facts-index
description: Rebuilds the index of the project's source documents (agnos-process/0.facts), where every piece of information has a permanent FACT-XXX-NNN identifier. USE FOR - a file added, changed or removed in agnos-process/0.facts; the facts-search skill reporting that there is no index; improving an extractor. Not for searching - use facts-search.
---

# Fact index

Implements FTR-IDX-001 (ADR-IDX-001). Never edit `facts.jsonl` nor the files of `_index/text/` by hand.

## Procedure

Run from the project's root. `<python>` is `.claude/skills/facts-index/.venv/Scripts/python` on Windows,
`.claude/skills/facts-index/.venv/bin/python` elsewhere.

1. If the environment does not exist, create it:
   ```
   python -m venv .claude/skills/facts-index/.venv
   <python> -m pip install -r .claude/skills/facts-index/requirements.txt
   ```
2. For a new document, check that a source of `agnos-process/0.facts/_index/sources.json` covers its path; else add one:
   - `tri`: unused trigram; `title`; `paths`: patterns, the first source that matches owns the file;
   - `ocr`: Tesseract language (`eng`, `fra`) for scans and photographs, else they are refused or only inventoried;
   - `rows`: `true` when each line of the document is a table row;
   - `reference`: `true` for another project kept as a model: its facts are searched only on request.
     Add an `ORIGIN.md` to its folder: address, commit, licence, copy rule, excluded parts.
3. Run `<python> .claude/skills/facts-index/scripts/build_facts.py`.
   - Exit code `0`: it prints the numbers of new, changed, unchanged and newly retired facts.
   - Exit code `1`: `facts.jsonl` is not written; the message names the undeclared files or the error.
4. For each changed or retired fact, search its identifier in the project and check what cites it.
5. Commit the document, `sources.json`, `facts.jsonl` and `_index/text/` together.

Tesseract must be on the `PATH` only to convert a new or changed scan.

## Rules of the identifiers

- An identifier belongs to a source file and a place in it (page and heading, row, symbol). A corrected text keeps it.
- Renaming or moving a source file, or changing how headings are found, retires its facts and creates new ones.
- A stored text is reused while its source is unchanged: after a change in `convert.py`, delete the texts to redo.

## Files

| Path | Role |
|---|---|
| `agnos-process/0.facts/_index/sources.json` | Declared sources, edited by hand |
| `agnos-process/0.facts/_index/facts.jsonl` | The facts, one per line, versioned |
| `agnos-process/0.facts/_index/text/` | Text of converted documents, page by page, versioned |
| `agnos-process/0.facts/_index/cache/` | Search database, rebuilt by `facts-search`, not versioned |
| `scripts/factlib/extractors.py` | Extractor of each file format: add a new format here |
| `tests/` | Run each file with `<python>` after any change |
