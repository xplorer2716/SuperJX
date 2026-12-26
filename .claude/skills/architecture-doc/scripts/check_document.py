"""Checks what the architecture document cites: identifiers, files, code names, table of traceability (RQ-DOC-008, DEC-DOC-004)."""
import re
import sys

from code_model import IDENTIFIER, ROOT, all_types, source_files
from traceability import DOCUMENT, gaps, index, parts, table

FENCE = re.compile(r"^```.*?^```$", re.DOTALL | re.MULTILINE)
MERMAID = re.compile(r"^```mermaid\n(.*?)^```$", re.DOTALL | re.MULTILINE)
SPAN = re.compile(r"`([^`\n]+)`")
LINK = re.compile(r"\]\((?!https?:|#)([^)#\s]+)(?:#[^)]*)?\)|<img[^>]*\ssrc=\"([^\"]+)\"")
PATH = re.compile(r"^[\w.\-]+(?:/[\w.\-]+)*/?$")
FILE_SUFFIX = re.compile(r"\.(?:cpp|hpp|json|md|cmake|txt|yml|py|svg|ttf)$")
CODE_NAME = re.compile(r"^(?:[A-Za-z_]\w*::)*~?[A-Za-z_]\w*(?:\(\))?$")
CALL = re.compile(r"\b(~?[A-Za-z_]\w*)\(")
FOLDERS = ("", "docs/", "src/", "tests/", "agnos-process/")
OWN_NAME = re.compile(r"[a-z][A-Z]|::|\(\)|_")  # A word of the language is not a name of the code
PROJECT_NAMES = {"SuperJX", "superjx"}
# Files that the build or the program writes, which are not in the project
WRITTEN_FILES = {"SuperJX/settings.json", "Tokens.hpp"}
# Namespaces of the other libraries
FOREIGN = {"std", "juce"}


def known_names():
    """Names written in the code of the program, whatever declares them (RQ-DOC-008)."""
    names = set(PROJECT_NAMES)
    for source in source_files().values():
        names |= source.names | {source_name for each in source.types for source_name in each.name.split("::")}
    return names


def missing_file(path):
    """Tells whether no folder of the project has this file (RQ-DOC-008)."""
    return not any((ROOT / folder / path).exists() for folder in FOLDERS)


def faults(text):
    """What the text cites and that does not exist (RQ-DOC-008)."""
    names, types = known_names(), all_types()
    for identifier in sorted(set(IDENTIFIER.findall(text)) - set(index())):
        yield f"unknown identifier {identifier}"
    for groups in LINK.findall(text):
        path = next(filter(None, groups))
        if not (DOCUMENT.parent / path).exists():
            yield f"broken link {path}"
    for span in sorted(set(SPAN.findall(FENCE.sub("", text)))):
        if IDENTIFIER.search(span):
            continue
        if FILE_SUFFIX.search(span) or (PATH.match(span) and "/" in span):
            if span not in WRITTEN_FILES and missing_file(span):
                yield f"unknown file {span}"
        elif CODE_NAME.match(span) and OWN_NAME.search(span):
            unknown = [part for part in re.split("::", span.removesuffix("()").lstrip("~")) if part.lstrip("~") not in names | FOREIGN]
            if unknown or ("::" in span and span.split("::")[0] in types and span.split("::")[-1].removesuffix("()") not in names):
                yield f"unknown code name {span}"
    for block in MERMAID.findall(text):
        for name in sorted(set(CALL.findall(block))):
            if OWN_NAME.search(name) and name.lstrip("~") not in names:
                yield f"unknown function {name}() in a diagram"


def main():
    """Reports the faults, then the requirements that nothing cites (RQ-DOC-008)."""
    text = DOCUMENT.read_text(encoding="utf-8")
    _, written, _ = parts(text)
    found = list(faults(text.replace(written, "")))
    found += [f"unknown identifier {each} in the table" for each in sorted(set(IDENTIFIER.findall(written)) - set(index()))]
    if written != table():
        found.append("the table of traceability is out of date: run traceability.py")
    without_code, without_test = gaps()
    print(f"requirements without code: {', '.join(without_code) or 'none'}")
    print(f"requirements without test: {', '.join(without_test) or 'none'}")
    print("\n".join(found) or "no fault")
    sys.exit(1 if found else 0)


if __name__ == "__main__":
    main()
