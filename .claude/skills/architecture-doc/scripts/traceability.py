"""Writes the traceability table of the architecture document from the ADRs, the code and the tests (RQ-DOC-006, DEC-DOC-005)."""
import re
import sys
from functools import cache
from pathlib import Path, PurePosixPath

from code_model import ROOT, identifiers_in, source_files, tracked_files

DOCUMENT = ROOT / "docs/architecture.md"
INDEX = ROOT / "agnos-process/process.idx.md"
START = "<!-- traceability: written by the skill architecture-doc, never by hand -->"
END = "<!-- end of traceability -->"
NONE = "—"
# Features about the project itself, which the program does not implement
PROCESS_FEATURES = {"FTR-DOC-001", "FTR-IDX-001"}
TOOL_FILES = ("cmake", "tools", ".github/actions", ".github/workflows", "CMakeLists.txt", "CMakePresets.json",
              "src/**/CMakeLists.txt", "data", "third_party/**/*.cmake", ".claude/skills")
TEST_FILES = ("tests",)
READABLE = {".cpp", ".hpp", ".cmake", ".txt", ".json", ".yml", ".yaml", ".py", ".sh", ".md", ".mjs", ".cjs"}
OWN_FOLDER = ".claude/skills/architecture-doc/"
SKILL_TESTS = re.compile(r"^\.claude/skills/[^/]+/tests/")  # Their identifiers are samples


@cache
def index():
    """Definitions of the process, by identifier: document, first line, last line and title (RQ-DOC-006)."""
    found, document = {}, None
    for line in INDEX.read_text(encoding="utf-8").splitlines():
        if line.startswith("@"):
            document = line[1:]
        elif re.match(r"[A-Z]+-[A-Z]{3}-\d{3}\|", line):
            identifier, lines, _, title = line.split("|", 3)
            first, last = map(int, lines.split("-"))
            found[identifier] = (document, first, last, title)
    return found


def definition(identifier):
    """Text of a definition of the process (DEC-DOC-005)."""
    document, first, last, _ = index()[identifier]
    return "\n".join((ROOT / document).read_text(encoding="utf-8").splitlines()[first - 1:last])


@cache
def decisions():
    """Decisions that cite each requirement, or that a requirement cites (DEC-DOC-005)."""
    found = {}
    for identifier in index():
        if identifier.startswith("DEC-"):
            for cited in identifiers_in(definition(identifier)):
                found.setdefault(cited, set()).add(identifier)
        elif identifier.startswith("RQ-"):
            found.setdefault(identifier, set()).update(
                cited for cited in identifiers_in(definition(identifier)) if cited.startswith("DEC-"))
    return found


@cache
def records():
    """ADRs whose text cites each requirement, for those that no decision cites (DEC-DOC-005)."""
    found = {}
    for identifier in index():
        if identifier.startswith("ADR-"):
            for cited in identifiers_in(definition(identifier)):
                found.setdefault(cited, set()).add(identifier)
    return found


@cache
def citations():
    """Identifiers cited by the files of the program and of its tools, and by the tests (DEC-DOC-005)."""
    code = {path: source.cited for path, source in source_files().items()}
    tests = {}
    for group, patterns in ((code, TOOL_FILES), (tests, TEST_FILES)):
        for path in tracked_files(*patterns):
            if path not in code and Path(path).suffix in READABLE and not path.startswith(OWN_FOLDER) and not SKILL_TESTS.match(path):
                text = " ".join((ROOT / path).read_text(encoding="utf-8").replace("//", " ").split())
                group[path] = identifiers_in(text)
    return code, tests


def files_citing(identifier, group):
    """Files of a group that cite an identifier (RQ-DOC-006)."""
    return sorted(path for path, cited in group.items() if identifier in cited)


def shown(paths, root):
    """Files on one line: a header and its source are one entry, without the common folder (RQ-DOC-006)."""
    entries = {}
    for path in paths:
        short = path.removeprefix(root)
        suffix = PurePosixPath(short).suffix
        stem = short.removesuffix(suffix) if suffix in (".cpp", ".hpp") else short
        entries.setdefault(stem, []).append(suffix if suffix in (".cpp", ".hpp") else "")
    names = [f"`{stem}{suffixes[0] if len(suffixes) == 1 else '.{cpp,hpp}'}`" for stem, suffixes in entries.items()]
    return ", ".join(names) or NONE


def requirements_of(feature):
    """Requirements of a feature, in the order of their document (RQ-DOC-006)."""
    document = index()[feature][0]
    return [identifier for identifier, (place, *_) in index().items() if place == document and identifier.startswith("RQ-")]


def features():
    """Features of the program, in the order of the index (RQ-DOC-006)."""
    return [identifier for identifier in index() if identifier.startswith("FTR-") and identifier not in PROCESS_FEATURES]


def table():
    """The whole table, one part for each feature (RQ-DOC-006, DEC-DOC-005)."""
    code, tests = citations()
    lines = [START, ""]
    for feature in features():
        document, *_, title = index()[feature]
        requirements = requirements_of(feature)
        lines += ["<details>", f"<summary><b>{feature}</b> {title} ({len(requirements)} requirements)</summary>", "",
                  f"Source: [{PurePosixPath(document).name}](../{document})", "",
                  "| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |", "|---|---|---|---|"]
        for requirement in requirements:
            chosen = ", ".join(sorted(decisions().get(requirement) or records().get(requirement, ()))) or NONE
            lines.append(f"| **{requirement}** {index()[requirement][3]} | {chosen} | "
                         f"{shown(files_citing(requirement, code), 'src/')} | {shown(files_citing(requirement, tests), 'tests/')} |")
        lines += ["", "</details>", ""]
    return "\n".join([*lines, END])


def gaps():
    """Requirements of the program that no code cites, and those that no test cites (RQ-DOC-006, RQ-DOC-008)."""
    code, tests = citations()
    requirements = [requirement for feature in features() for requirement in requirements_of(feature)]
    return ([each for each in requirements if not files_citing(each, code)],
            [each for each in requirements if not files_citing(each, tests)])


def parts(text):
    """Document before, in and after the marks of the table (DEC-DOC-005)."""
    if text.count(START) != 1 or text.count(END) != 1:
        sys.exit(f"traceability: {DOCUMENT.name} must have each mark of the table once")
    before, rest = text.split(START)
    inside, after = rest.split(END)
    return before, START + inside + END, after


def main():
    """Replaces the table of the document (RQ-DOC-006)."""
    text = DOCUMENT.read_text(encoding="utf-8")
    before, _, after = parts(text)
    DOCUMENT.write_text(before + table() + after, encoding="utf-8")
    without_code, without_test = gaps()
    print(f"without code: {', '.join(without_code) or 'none'}\nwithout test: {', '.join(without_test) or 'none'}")


if __name__ == "__main__":
    main()
