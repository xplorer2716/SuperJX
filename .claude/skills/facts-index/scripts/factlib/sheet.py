"""Rows of an ODS spreadsheet (RQ-IDX-001, RQ-IDX-003, DEC-IDX-005)."""
from .inventory import file_fact
from .model import Draft

ROW_KIND = "row"
MAX_REPEAT = 100


def _cells(row):
    """Cell texts of a row, repeated and merged cells expanded (RQ-IDX-001)."""
    from odf import teletype
    from odf.namespaces import TABLENS

    values, merged = [], ""
    for cell in row.childNodes:
        repeat = min(int(cell.attributes.get((TABLENS, "number-columns-repeated"), 1)), MAX_REPEAT)
        if cell.qname[1] == "covered-table-cell":
            values += [merged] * repeat
        else:
            merged = " ".join(teletype.extractText(cell).split())
            values += [merged] * repeat
    return values


def _is_data(cells):
    """A data row has a label and at least one number (RQ-IDX-001)."""
    return bool(cells[0]) and any(cell[:1].isdigit() for cell in cells[1:])


def _headers(rows):
    """Column names, joined over the header rows just above the data (RQ-IDX-001)."""
    width = max(map(len, rows))
    padded = [row + [""] * (width - len(row)) for row in rows]
    return [" ".join(filter(None, column)) for column in zip(*padded)]


def extract(file):
    """One fact for the file, then one per data row, each value with its column name (RQ-IDX-001)."""
    from odf.opendocument import load
    from odf.table import Table, TableRow

    facts = [file_fact(file)]
    for table in load(str(file.path)).getElementsByType(Table):
        name, position, pending, headers = table.getAttribute("name"), 0, [], []
        for row in table.getElementsByType(TableRow):
            first = position + 1
            position += int(row.getAttribute("numberrowsrepeated") or 1)
            cells = _cells(row)
            if not any(cells):
                pending = []
            elif not _is_data(cells):
                pending.append(cells)
            else:
                headers = _headers(pending) if pending else headers
                pending = []
                values = [f"{header}={cell}" for header, cell in zip(headers[1:], cells[1:]) if cell]
                facts.append(Draft(f"{name}/{cells[0]}", f"sheet {name} row {first}", ROW_KIND, cells[0], "; ".join(values)))
    return facts
