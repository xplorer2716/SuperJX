"""Choice of the extractor of each file format (RQ-IDX-001, DEC-IDX-005)."""
from . import code, documents, inventory, sheet, sysex
from .convert import HTML_SUFFIXES, IMAGE_SUFFIXES

DOCUMENT_SUFFIXES = {".pdf", documents.TEXT_SUFFIX, *HTML_SUFFIXES, *IMAGE_SUFFIXES}
BY_SUFFIX = {
    ".cs": code.extract,
    ".ods": sheet.extract,
    ".syx": sysex.extract,
    **dict.fromkeys(DOCUMENT_SUFFIXES, documents.extract),
}


def extract(file):
    """Facts of one file; formats without an extractor get an inventory entry (DEC-IDX-005)."""
    return BY_SUFFIX.get(file.path.suffix.lower(), inventory.extract)(file)
