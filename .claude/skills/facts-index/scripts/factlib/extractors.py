"""Choice of the extractor of each file format (RQ-IDX-001, DEC-IDX-005)."""
from . import inventory

BY_SUFFIX = {}


def extract(file):
    """Facts of one file; formats without an extractor get an inventory entry (DEC-IDX-005)."""
    return BY_SUFFIX.get(file.path.suffix.lower(), inventory.extract)(file)
