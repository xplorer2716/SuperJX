"""Model of the source code read by tree-sitter: types, relations, includes, cited identifiers (RQ-DOC-007, RQ-DOC-008, DEC-DOC-002)."""
import re
import subprocess
import sys
from dataclasses import dataclass, field
from functools import cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / ".claude/skills/facts-index/scripts"))

import tree_sitter  # noqa: E402
import tree_sitter_cpp  # noqa: E402
from factlib.languages import CPP  # noqa: E402

SOURCES = "src"
CPP_SUFFIXES = {".cpp", ".hpp"}
IDENTIFIER = re.compile(r"\b(?:FTR|RQ|ADR|DEC|PLAN|TASK)-[A-Z]{3}-\d{3}\b")
IDENTIFIER_RANGE = re.compile(r"\b((?:RQ|DEC)-[A-Z]{3}-)(\d{3}) to (?:(?:RQ|DEC)-[A-Z]{3}-)?(\d{3})\b")
INHERITS, OWNS, REFERS = "inherits", "owns", "refers"
TYPE_KINDS = {"class", "struct", "enum"}
# Macros of JUCE without a semicolon, which the grammar takes for the start of something else
MACROS = re.compile(rb"\bJUCE_DECLARE_\w+\s*\(\w+\)|\bJUCE_CALLTYPE\b")
OTHER_LIBRARIES = {"juce", "std"}
SHARED = "SharedResourcePointer"  # One object for the whole process, which its users do not own
NAME_NODES = {"type_identifier", "identifier", "field_identifier", "namespace_identifier"}


@dataclass
class Type:
    """A class, a structure or an enumeration, with the names of the types that it uses (RQ-DOC-007)."""
    name: str
    kind: str
    path: str
    bases: list = field(default_factory=list)
    members: list = field(default_factory=list)  # (relation, name of the type)
    declared: set = field(default_factory=set)  # Names of its own members
    abstraction: str = ""  # "interface" if it has pure virtual functions only, "abstract" if it has others


@dataclass
class SourceFile:
    """What a C++ file declares, includes and cites (RQ-DOC-007, RQ-DOC-008)."""
    path: str
    includes: list = field(default_factory=list)
    types: list = field(default_factory=list)
    names: set = field(default_factory=set)
    cited: set = field(default_factory=set)


def identifiers_in(text):
    """Identifiers of a text, those of a range such as "RQ-DAW-001 to RQ-DAW-005" included (RQ-DOC-008)."""
    found = set(IDENTIFIER.findall(text))
    for prefix, first, last in IDENTIFIER_RANGE.findall(text):
        found |= {f"{prefix}{number:03}" for number in range(int(first), int(last) + 1)}
    return found


def tracked_files(*patterns):
    """Files of the project that Git knows or could add (RQ-DOC-008)."""
    command = ["git", "-C", str(ROOT), "ls-files", "--cached", "--others", "--exclude-standard", "-z", "--", *patterns]
    listed = subprocess.run(command, check=True, capture_output=True, text=True).stdout.split("\0")
    return sorted({path for path in listed if path and (ROOT / path).is_file()})


def walk(node):
    """The node and all those below it (DEC-DOC-002)."""
    yield node
    for child in node.children:
        yield from walk(child)


def text_of(node):
    """Source text of a node (DEC-DOC-002)."""
    return node.text.decode("utf-8")


def _type_names(node):
    """Names of the types of the program written in a node; juce::Colour is not ours (RQ-DOC-007)."""
    names = []
    for each in walk(node):
        if each.type != "type_identifier":
            continue
        holder = each.parent.parent if each.parent.type == "template_type" else each.parent
        scope = holder.child_by_field_name("scope") if holder is not None and holder.type == "qualified_identifier" else None
        if scope is None or text_of(scope) not in OTHER_LIBRARIES:
            names.append(text_of(each))
    return names


def parse(path):
    """Syntax tree of a C++ file, whose macros are blanked without moving anything (DEC-DOC-002)."""
    parser = tree_sitter.Parser(tree_sitter.Language(tree_sitter_cpp.language()))
    content = (ROOT / path).read_bytes()
    return parser.parse(MACROS.sub(lambda found: b" " * len(found.group()), content)).root_node


def _members(body):
    """Data members of a type: owned by value or by a smart pointer, or only referred to (RQ-DOC-007)."""
    for item in body.named_children:
        declarators = item.children_by_field_name("declarator")
        if item.type != "field_declaration" or not declarators or any(
                each.type == "function_declarator" for declarator in declarators for each in walk(declarator)):
            continue
        is_reference = any(declarator.type in ("reference_declarator", "pointer_declarator") for declarator in declarators)
        declared = item.child_by_field_name("type")
        is_reference = is_reference or SHARED in text_of(declared)
        is_call = "std::function" in text_of(declared)
        for name in [] if is_call else _type_names(declared):
            yield (REFERS if is_reference else OWNS), name


def _bases(node):
    """Names of the base classes (RQ-DOC-007)."""
    clause = next((child for child in node.children if child.type == "base_class_clause"), None)
    if clause is None:
        return []
    return [text_of(base).split("::")[-1] for base in clause.named_children if base.type in ("type_identifier", "qualified_identifier")]


def _abstraction(body, name):
    """Tells an interface, which has pure virtual functions only, from an abstract class with code of its own (RQ-DOC-007)."""
    special = {name, f"~{name}", "operator="}
    functions = [item for item in body.named_children
                 if CPP.symbol_of(item).kind in ("declaration", "function") and not set(CPP.symbol_of(item).names) <= special]
    pure = [item for item in functions if re.search(r"=\s*0\s*;$", text_of(item))]
    if not pure:
        return ""
    return "interface" if len(pure) == len(functions) else "abstract"


def _types(node, path, scope=()):
    """Types declared in a node, nested ones included, with the C++ profile of the fact index (RQ-DOC-007, DEC-DOC-002)."""
    for child in node.named_children:
        symbol = CPP.symbol_of(child)
        if symbol.kind in TYPE_KINDS:
            name = "::".join((*scope, symbol.names[0]))
            specifier = symbol.members.parent
            declared = {each for item in symbol.members.named_children for each in CPP.symbol_of(item).names}
            yield Type(name, symbol.kind, path, _bases(specifier), list(_members(symbol.members)), declared,
                       _abstraction(symbol.members, symbol.names[0]))
            yield from _types(symbol.members, path, (name,))
        elif symbol.members is not None:
            yield from _types(symbol.members, path, scope)


def read_source(path):
    """Model of one C++ file (RQ-DOC-007, RQ-DOC-008)."""
    root = parse(path)
    source = SourceFile(path, types=list(_types(root, path)))
    comments = []
    for node in walk(root):
        if node.type == "preproc_include" and (target := node.child_by_field_name("path")).type == "string_literal":
            source.includes.append(text_of(target).strip('"'))
        elif node.type == "comment":
            comments.append(re.sub(r"^\s*/{2,3}<?\s?", "", text_of(node)))
        elif node.type in NAME_NODES:
            source.names.add(text_of(node))
    source.cited = identifiers_in(" ".join(" ".join(comments).split()))
    return source


@cache
def source_files():
    """Models of the files of the program, by path (DEC-DOC-002)."""
    return {path: read_source(path) for path in tracked_files(SOURCES) if Path(path).suffix in CPP_SUFFIXES}


@cache
def all_types():
    """Types of the program, by name; two of them with one name are a list (RQ-DOC-007)."""
    types = {}
    for source in source_files().values():
        for each in source.types:
            types.setdefault(each.name, []).append(each)
    return types


def has_member(name, member):
    """Tells whether a type of the program or one of its bases declares a member, or is built or destroyed by it (RQ-DOC-008)."""
    own = name.split("::")[-1]
    return any(member in each.declared or member in (own, f"~{own}")
               or any(base != name and has_member(base, member) for base in each.bases)
               for each in all_types().get(name, []))


def resolved(target, scope, names):
    """Full name of a type written inside another one, looked for from the inner scope to the outer ones, or None (RQ-DOC-007)."""
    parts = scope.split("::")
    candidates = ("::".join((*parts[:depth], target)) for depth in range(len(parts), -1, -1))
    return next((each for each in candidates if each in names), None)


def relations(names):
    """Relations between the types of a list, as (from, relation, to), without duplicates (RQ-DOC-007)."""
    types, found = all_types(), []
    for name in names:
        for each in types[name]:
            pairs = [(INHERITS, base) for base in each.bases] + each.members
            # A structure nested in a class stands for it
            pairs += [member for inner, declared in types.items() if inner.startswith(name + "::") and inner not in names
                      for one in declared for member in one.members]
            for relation, target in pairs:
                other = resolved(target, name, names)
                if other is not None and other != name and (name, relation, other) not in found:
                    found.append((name, relation, other))
    owned = {(start, end) for start, relation, end in found if relation == OWNS}
    return [each for each in found if each[1] != REFERS or (each[0], each[2]) not in owned]
