"""Sections and identified list items of Markdown files (RQ-IDX-012, DEC-IDX-008)."""
import re

from .inventory import file_fact
from .model import Draft
from .texts import decode, parts, slug

SECTION_KIND = "section"
ITEM_KIND = "item"
FENCE = re.compile(r"\s*(```|~~~)")
TITLE = re.compile(r"(#{1,6})\s+(.+?)\s*#*$")
ITEM = re.compile(r"[-*] \**([A-Z]{2,5}-[A-Z]{3}-\d{3})\b")
SHOWN_TITLES = 2


def _blocks(lines):
    """Yields (titles, item identifier or nothing, first line number, lines) for each section and item (RQ-IDX-012)."""
    titles, item, first, block, fenced = [], "", 1, [], False
    for number, line in enumerate(lines, 1):
        fence = FENCE.match(line)
        title = None if fenced or fence else TITLE.match(line)
        start = None if fenced or fence else ITEM.match(line)
        if fence:
            fenced = not fenced
        if title or start:
            yield [text for _, text in titles], item, first, block
            item, first, block = "", number + 1, []
        if title:
            level = len(title[1])
            titles = [(depth, text) for depth, text in titles if depth < level] + [(level, title[2])]
        else:
            if start:
                item, first = start[1], number
            block.append(line)
    yield [text for _, text in titles], item, first, block


def _located_parts(first, lines):
    """Texts of a block with their line ranges, blank lines around left out (RQ-IDX-003)."""
    while lines and not lines[0].strip():
        first, lines = first + 1, lines[1:]
    while lines and not lines[-1].strip():
        lines = lines[:-1]
    for text in parts(lines):
        last = first + text.count("\n")
        yield f"lines {first}-{last}", text
        first = last + 1


def extract(file):
    """One fact for the file, then one per section and per identified item (RQ-IDX-012)."""
    facts = [file_fact(file)]
    for titles, item, first, lines in _blocks(decode(file.path.read_bytes()).split("\n")):
        shown = " > ".join([*titles[-SHOWN_TITLES:], *filter(None, [item])]) or file.path.name
        key = item or "/".join(map(slug, titles[-SHOWN_TITLES:]))
        facts += [Draft(key, position, ITEM_KIND if item else SECTION_KIND, shown, text)
                  for position, text in _located_parts(first, lines)]
    return facts
