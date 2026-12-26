---
name: architecture-doc
description: Keeps docs/architecture.md true to the code of SuperJX. Reads the C++ code with tree-sitter, draws the class and layer views with ELK and matplotlib, writes the traceability table and checks every name cited. USE FOR - a class, a layer, a thread or a scenario of the program that changes; finding the requirements without code or without test; a fault reported by the check of the document. Not for searching the source documents - use facts-search.
---

# Architecture document

Implements RQ-DOC-006 to RQ-DOC-008 (ADR-DOC-001). Run the commands from the project's root.

## Installation, once

Needs Python 3.11, Node.js and a network connection. `<python>` is `.claude/skills/architecture-doc/.venv/bin/python`, or
`.claude/skills/architecture-doc/.venv/Scripts/python.exe` on Windows.

```
python -m venv .claude/skills/architecture-doc/.venv
<python> -m pip install -r .claude/skills/architecture-doc/requirements.txt
npm install --prefix .claude/skills/architecture-doc
```

## Procedure

1. Change the text or the Mermaid scenarios of `docs/architecture.md`. After a change of the calls between threads, read the code of
   the scenario again: no tool checks its order.
2. For a new or renamed class, change `views.json`, then draw. The relations are read in the code, never written by hand:
   `<python> .claude/skills/architecture-doc/scripts/draw_views.py [view]`
3. Refresh the index with the skill `agnos-index`, then the table:
   `<python> .claude/skills/architecture-doc/scripts/traceability.py`
4. Check the names, the files, the links, the identifiers and the table (limits below):
   `<python> .claude/skills/architecture-doc/scripts/check_document.py`
5. Draw the Mermaid blocks, where Playwright is installed (a second argument is a folder for the pictures):
   `node .claude/skills/architecture-doc/scripts/render_mermaid.cjs docs/architecture.md`
6. Look at the pictures that changed, then commit them with the document.

The check fails on a fault. The requirements without code or test are listed only: section 8 of the document gives their reasons.

## Limits of the check

- In a diagram, the function that starts a message must be one of its receiver. The other functions of the message, and those of a
  message to itself, must only exist somewhere in the code.
- A class of one word, such as "Canvas", is not recognised inside the sentence of a diagram.
- A member that a class could inherit from JUCE must only be written somewhere in the code.
- The relations of the class diagrams written by hand, and the order of the scenarios, are not checked.

## Files

| Path | Role |
|---|---|
| `views.json` | Classes of each view, by layer |
| `scripts/code_model.py` | Types, relations, includes and cited identifiers, with the C++ profile of `facts-index` |
| `scripts/draw_views.py`, `scripts/layout.mjs` | Drawing with matplotlib, places given by ELK |
| `scripts/traceability.py` | Table between the two marks of the document |
| `scripts/check_document.py`, `scripts/render_mermaid.cjs` | Checks |
