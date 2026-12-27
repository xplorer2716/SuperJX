"""Checks what the architecture document cites: identifiers, files, code names, table of traceability (RQ-DOC-008, DEC-DOC-004)."""
import re
import sys
from functools import cache
from pathlib import PurePosixPath

from code_model import CPP_SUFFIXES, IDENTIFIER, ROOT, all_types, has_member, read_source, source_files, tracked_files
from traceability import DOCUMENT, gaps, index, parts, table

FENCE = re.compile(r"^```.*?^```$", re.DOTALL | re.MULTILINE)
MERMAID = re.compile(r"^```mermaid\n(.*?)^```$", re.DOTALL | re.MULTILINE)
SPAN = re.compile(r"`([^`\n]+)`")
LINK = re.compile(r"\]\((?!https?:)([^)#\s]*)(?:#([^)]*))?\)")
IMAGE = re.compile(r"<img[^>]*\ssrc=\"([^\"]+)\"")
HEADING = re.compile(r"^#+ (.+)$", re.MULTILINE)
PATH = re.compile(r"^[\w.\-]+(?:/[\w.\-]+)*/?$")
FILE_SUFFIX = re.compile(r"\.(?:cpp|hpp|json|md|cmake|txt|yml|py|svg|ttf)$")
CODE_NAME = re.compile(r"^~?[A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)*(?:\(\))?$")
CALL = re.compile(r"(~?[A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)*)\(")
DOTTED = re.compile(r"\b([A-Z]\w*)\.(?=\w+\()")  # Member written with a point, for a class
NOT_SENTENCE = re.compile(r"^\s*(?:participant|actor|box) .*$", re.MULTILINE)
QUOTED = re.compile(r'"([^"]*)"')
PARTICIPANT = re.compile(r"^\s*(?:participant|actor) (\w+) as (.+)$", re.MULTILINE)
MESSAGE = re.compile(r"^\s*(\w+)-{1,2}>>(\w+): (.+)$", re.MULTILINE)
CLASS_BLOCK = re.compile(r"^\s*class (\w+)(?: \{(.*?)^\s*\})?", re.DOTALL | re.MULTILINE)
CLASS_RELATION = re.compile(r'^\s*(\w+) (?:"[^"]*" )?[<*o|.\-]+[>*o|.\-]* (?:"[^"]*" )?(\w+)', re.MULTILINE)
OWN_NAME = re.compile(r"[a-z][A-Z]|::|_")  # In a sentence of a diagram, what cannot be a word of the language
FOLDERS = ("", "docs/", "src/", "tests/", "agnos-process/")
# What is around the program, in the diagrams
OUTSIDE = {"User", "System", "Keyboard", "Computer", "Inbox", "Values", "SuperJX"}
# Files that the build or the program writes, which are not in the project
WRITTEN_FILES = {"SuperJX/settings.json", "Tokens.hpp", "settings.json"}
BUILD_FILES = ("CMakeLists.txt", "CMakePresets.json", "src/**/CMakeLists.txt", "tests/CMakeLists.txt", "cmake", "tools/**/CMakeLists.txt")


@cache
def known_names():
    """Names written in the code, the tests, the tools and the build files, whatever declares them (RQ-DOC-008)."""
    names = {name for source in source_files().values() for name in source.names}
    for path in tracked_files("tests", "tools"):
        if PurePosixPath(path).suffix in CPP_SUFFIXES:
            names |= read_source(path).names
    for path in tracked_files(*BUILD_FILES):
        names |= set(re.findall(r"\w+", (ROOT / path).read_text(encoding="utf-8")))
    return names | {name for path in tracked_files(".claude/skills") for name in PurePosixPath(path).parts}


@cache
def file_names():
    """Names of the files of the project, without their folders (RQ-DOC-008)."""
    return {PurePosixPath(path).name for path in tracked_files()}


def missing_file(path):
    """Tells whether the project has no such file; without a folder, its name is enough (RQ-DOC-008)."""
    if path in WRITTEN_FILES or path in file_names() or any(each.endswith("/" + path) for each in tracked_files()):
        return False
    return not any((ROOT / folder / path).exists() for folder in FOLDERS)


def may_have(name, member):
    """Tells whether a class has a member, or could inherit it from another library (RQ-DOC-008)."""
    bases = {base for each in all_types()[name] for base in each.bases}
    is_open = any(base not in all_types() or (base != name and may_have(base, member)) for base in bases)
    return has_member(name, member) or (is_open and member in known_names())


def unknown_name(name):
    """Tells whether the code does not have this name, or this member in its class (RQ-DOC-008)."""
    name = name.removesuffix("()")
    if name in all_types():
        return False
    holder, _, member = name.rpartition("::")
    if holder in all_types():
        return not may_have(holder, member)
    return any(part.lstrip("~") not in known_names() for part in name.split("::"))


def words_of(label):
    """Code names of a sentence of a diagram, and the files that it names (RQ-DOC-008)."""
    for word in re.split(r"<br/>|[\s,()]+", label):
        if FILE_SUFFIX.search(word):
            yield word, missing_file(word)
        elif CODE_NAME.match(word) and OWN_NAME.search(word):
            yield word, unknown_name(word)


def diagram_faults(block):
    """What a diagram names and that does not exist; the function of a message must be one of its receiver (RQ-DOC-008)."""
    kind = block.split(None, 1)[0]
    participants = dict(PARTICIPANT.findall(block))
    for label in participants.values():
        if CODE_NAME.match(label) and label not in OUTSIDE and label not in all_types():
            yield f"participant {label}"
    for start, end, message in MESSAGE.findall(block):
        first = CALL.match(message)
        receiver = participants.get(end)
        if first and start != end and receiver in all_types() and first[1] not in all_types() and not may_have(receiver, first[1]):
            yield f"function {first[1]}() of {receiver}"
    if kind in ("sequenceDiagram", "stateDiagram-v2"):  # Messages, notes, titles of the blocks and transitions
        sentences = NOT_SENTENCE.sub("", block.split("\n", 1)[1])
        yield from (f"function {name}()" for name in CALL.findall(sentences) if unknown_name(name))
        yield from (word for word, is_unknown in words_of(sentences) if is_unknown)
    if kind == "classDiagram":
        for name, body in CLASS_BLOCK.findall(block):
            if name not in all_types():
                yield f"class {name}"
                continue
            for member in re.findall(r"^\s*([\w, ]+?)(?:\(.*\))?\s*$", body, re.MULTILINE):
                yield from (f"member {name}::{each}" for each in member.split(", ") if not has_member(name, each))
        yield from (f"class {name}" for pair in CLASS_RELATION.findall(block) for name in pair if name not in all_types())
    if kind == "flowchart":
        for label in QUOTED.findall(block):
            yield from (word for word, is_unknown in words_of(label) if is_unknown)
            yield from (f"function {name}()" for name in CALL.findall(label) if unknown_name(name))


def slug(heading):
    """Anchor that GitHub gives to a heading (RQ-DOC-008)."""
    return re.sub(r"[^\w\- ]", "", heading.lower()).replace(" ", "-")


def faults(text):
    """What the text cites and that does not exist (RQ-DOC-008)."""
    for identifier in sorted(set(IDENTIFIER.findall(text)) - set(index())):
        yield f"unknown identifier {identifier}"
    prose = FENCE.sub("", text)
    for path, anchor in [*LINK.findall(prose), *((image, "") for image in IMAGE.findall(prose))]:
        target = DOCUMENT.parent / path if path else DOCUMENT
        if not target.exists():
            yield f"broken link {path}"
        elif anchor:
            content = prose if target.resolve() == DOCUMENT else FENCE.sub("", target.read_text(encoding="utf-8"))
            if anchor not in {slug(heading) for heading in HEADING.findall(content)}:
                yield f"broken link {path}#{anchor}"
    for span in sorted(set(SPAN.findall(prose))):
        if FILE_SUFFIX.search(span) or (PATH.match(span) and "/" in span):
            if missing_file(span):
                yield f"unknown file {span}"
        elif CODE_NAME.match(span) and span not in OUTSIDE and unknown_name(span):
            yield f"unknown code name {span}"
        elif not CODE_NAME.match(span):
            yield from (f"unknown code name {name}() in {span}" for name in CALL.findall(DOTTED.sub(r"\1::", span)) if unknown_name(name))
    for block in MERMAID.findall(text):
        yield from (f"in a diagram, unknown {fault}" for fault in dict.fromkeys(diagram_faults(block)))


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
