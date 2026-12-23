---
name: facts-search
description: Searches the index of the project's source documents (agnos-process/0.facts - Vecoven JX-10 manual, SysEx and NRPN tables, Roland MKS-70 and PG-800 manuals, GB-800 source code, .syx patches) by keyword or FACT identifier. USE FOR - any question on JX-10, MKS-70, JX-8P or PG-800 parameters, MIDI, SysEx, NRPN, dumps or patches; checking what a FACT-XXX-NNN cited in an artifact or in code says; finding the fact to cite. Use it before opening any file of agnos-process/0.facts.
---

# Fact search

Implements RQ-IDX-007 (ADR-IDX-001). Any Python 3 runs it, with nothing to install. Run it from the project's root:

```
python .claude/skills/facts-search/scripts/search_facts.py cutoff NRPN
python .claude/skills/facts-search/scripts/search_facts.py FACT-NRS-022 FACT-VEC-205
```

- **Keywords**: 10 best facts, with identifier, kind, title, source, position and excerpt. All words are required; when
  no fact holds them all, the output says so and gives facts with some of them. `DCO 1`, `DCO-1` and `DCO1` are the
  same, so are `cutoff` and `Cuttoff`.
- **Identifiers**: whole text of each fact.
- `--source VEC`: one source; the trigrams are in `agnos-process/0.facts/_index/sources.json`.
- `--kind row`: one kind: `section`, `row` (table line), `sysex` (patch), `text`, `file`, or a code symbol (`class`,
  `method`, `field`...).
- `--limit 30`: more results.
- Exit code: `0` found, `1` nothing found, `2` no index (run the `facts-index` skill).

## Using a fact

- **Cite its identifier** in requirements, decisions, tasks and code comments that rest on it.
- **`OCR` mark**: the text comes from a scan and may be wrong. Read the page given in the source before using a value.
- **`RETIRED` mark**: the source no longer holds this fact. Do not cite it; search for its replacement.
- **Two sources that disagree**: the index reports both. Settle it in a requirement or a decision that cites both.
- A long section is split: ask for the next identifier to read on. Need the page layout? Read
  `agnos-process/0.facts/_index/text/<source file>.txt` at the mark `=== page N ===`.
