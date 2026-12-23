"""Symbols declared in program code, found with tree-sitter (RQ-IDX-005, DEC-IDX-005)."""
import textwrap

from .inventory import file_fact
from .model import Draft

TYPE_KINDS = {
    "class_declaration": "class", "struct_declaration": "struct", "interface_declaration": "interface",
    "record_declaration": "record", "enum_declaration": "enum", "delegate_declaration": "delegate",
}
MEMBER_KINDS = {
    "method_declaration": "method", "constructor_declaration": "constructor", "destructor_declaration": "destructor",
    "property_declaration": "property", "event_declaration": "event", "enum_member_declaration": "enum member",
}
FIELD_KINDS = {"field_declaration": "field", "event_field_declaration": "event"}
COMMENT_NODES = {"comment", "documentation_comment"}
TEXT_LIMIT = 2000
CUT_MARK = "\n[cut: read the source lines]"


def _last_row(node):
    """Last row that holds text of the node (RQ-IDX-003)."""
    return node.end_point.row - (node.end_point.column == 0 and node.end_point.row > node.start_point.row)


def _first_row(node):
    """First row of a declaration, comments just above it included (RQ-IDX-005)."""
    row, previous = node.start_point.row, node.prev_sibling
    while previous is not None and previous.type in COMMENT_NODES and _last_row(previous) == row - 1:
        before = previous.prev_sibling
        if before is not None and before.type not in COMMENT_NODES and _last_row(before) == previous.start_point.row:
            break
        row, previous = previous.start_point.row, before
    return row


def _names(node):
    """Names declared by a node: several for a field, one otherwise (RQ-IDX-005)."""
    if node.type not in FIELD_KINDS:
        return [node.child_by_field_name("name").text.decode("utf-8")]
    variables = next(child for child in node.named_children if child.type == "variable_declaration")
    return [child.child_by_field_name("name").text.decode("utf-8")
            for child in variables.named_children if child.type == "variable_declarator"]


def _declarations(node, scope=()):
    """Every (node, kind, qualified name) in document order (RQ-IDX-005)."""
    for child in node.named_children:
        kind = TYPE_KINDS.get(child.type) or MEMBER_KINDS.get(child.type) or FIELD_KINDS.get(child.type)
        inner = scope
        if kind:
            for name in _names(child):
                yield child, kind, ".".join((*scope, name))
            if child.type in TYPE_KINDS:
                inner = (*scope, name)
        if child.type not in MEMBER_KINDS and child.type not in FIELD_KINDS:
            yield from _declarations(child, inner)


def _text(lines, node, first, last):
    """Source text of a declaration; a type stops before its members (RQ-IDX-005)."""
    body = node.child_by_field_name("body")
    if node.type in TYPE_KINDS and body is not None and body.start_point.row > node.start_point.row:
        last = body.start_point.row - 1
    text = textwrap.dedent("\n".join(lines[first:last + 1])).strip()
    return text if len(text) <= TEXT_LIMIT else text[:TEXT_LIMIT] + CUT_MARK


def _decode(data):
    """Text of a code file, in UTF-8 or else in the Windows code page (RQ-IDX-010)."""
    try:
        return data.decode("utf-8-sig")
    except UnicodeDecodeError:
        return data.decode("cp1252")


def extract(file):
    """One fact for the file, then one per declared symbol (RQ-IDX-005)."""
    import tree_sitter
    import tree_sitter_c_sharp

    source = _decode(file.path.read_bytes()).replace("\r\n", "\n")
    lines = source.split("\n")
    parser = tree_sitter.Parser(tree_sitter.Language(tree_sitter_c_sharp.language()))
    facts = [file_fact(file)]
    for node, kind, name in _declarations(parser.parse(source.encode("utf-8")).root_node):
        first, last = _first_row(node), _last_row(node)
        facts.append(Draft(name, f"lines {first + 1}-{last + 1}", kind, name, _text(lines, node, first, last)))
    return facts
