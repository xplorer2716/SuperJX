"""Document extractor tests: RQ-IDX-001, RQ-IDX-003, RQ-IDX-004, RQ-IDX-009 (DEC-IDX-005, DEC-IDX-006)."""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

from factlib import convert, documents  # noqa: E402
from factlib.model import Source, SourceFile  # noqa: E402

FACTS = Path(__file__).resolve().parents[4] / "agnos-process" / "0.facts"
PLAIN = Source("TST", "Test source", ())
OCR = Source("TST", "Test source", (), ocr="eng")
MANUAL = "vecoven/Vecoven_JX_10_MANUAL_V3.21.pdf"
ROWS = Source("TST", "Test source", (), rows=True)
HTML = "Colin Fraser/SysEx Commands for JX10se.htm"
CHEAT_SHEET = "vecoven/Super JX Vecoven 3.X NRPN cheat sheet.pdf"


class DocumentTest(unittest.TestCase):
    """RQ-IDX-001, RQ-IDX-003, RQ-IDX-004, RQ-IDX-009."""

    def setUp(self):
        """Creates an empty facts folder (RQ-IDX-004)."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)

    def file(self, name, source=PLAIN, data=b"%PDF"):
        """Creates a source file (RQ-IDX-004)."""
        (self.root / name).write_bytes(data)
        return SourceFile(self.root, name, source)

    def copy(self, name, source):
        """Copies a real source file (RQ-IDX-001)."""
        return self.file(Path(name).name, source, (FACTS / name).read_bytes())

    def test_unchanged_source_is_not_converted_again(self):
        """RQ-IDX-004: Given a stored text, When extracted again, Then no conversion runs, until the source changes."""
        with mock.patch.object(convert, "run", return_value=convert.Converted("tool 1", False, ["Text of the page"])) as run:
            file = self.file("a.pdf")
            first = documents.extract(file)
            self.assertEqual(documents.extract(file), first)
            self.assertEqual(run.call_count, 1)
            documents.extract(self.file("a.pdf", data=b"%PDF changed"))
            self.assertEqual(run.call_count, 2)

    def test_sections_are_separate_facts_with_their_page(self):
        """RQ-IDX-001, RQ-IDX-003: Given headings, When extracted, Then each section is a fact, continued on the next page."""
        major, minor = convert.HEADING_MARKS
        pages = [f"{major}SECTION 1\n{minor}Tuning\nTurn the knob.\n{minor}Saving\nPress WRITE.",
                 f"Then ENTER.\n{major}SECTION 2\nOther text."]
        with mock.patch.object(convert, "run", return_value=convert.Converted("tool 1", False, pages)):
            facts = documents.extract(self.file("a.pdf"))[1:]
        self.assertEqual([(fact.title, fact.pos, fact.text) for fact in facts], [
            ("SECTION 1 > Tuning", "page 1", "Turn the knob."),
            ("SECTION 1 > Saving", "page 1", "Press WRITE."),
            ("SECTION 1 > Saving (continued)", "page 2", "Then ENTER."),
            ("SECTION 2", "page 2", "Other text.")])

    def test_bold_values_are_not_headings(self):
        """RQ-IDX-001: Given bold lines of the manual, When checked, Then values, references and sentences are no headings."""
        for text in ("4.6 EDITING PROCEDURE", "a. Key Mode", "1) Level", "VCF (Voltage Controlled Filter)", "COMPATIBILITY MODES.", "d.SPECIFICATIONS"):
            self.assertTrue(convert.is_heading(text), text)
        for text in ("00 to 99", "-50 to 00 to +50", "# Parameter", "(See page 10)", "function is turned on.", "Number",
                     "Patch Memories on the JX-10.", "[16 PATCH MEMORY ....... ON]", "MIDI CHANNEL ........ 1", "I –xx ******* Recall *******", "ON - OFF", "OFF – 25%"):
            self.assertFalse(convert.is_heading(text), text)

    def test_heading_at_page_start_replaces_the_earlier_one(self):
        """RQ-IDX-001: Given a page that starts with a minor heading, When extracted, Then the earlier minor one is dropped."""
        minor = convert.HEADING_MARKS[convert.MINOR]
        pages = [f"{minor}MIXER\nLevels.", f"{minor}VCF\nCutoff."]
        with mock.patch.object(convert, "run", return_value=convert.Converted("tool 1", False, pages)):
            facts = documents.extract(self.file("a.pdf"))[1:]
        self.assertEqual([fact.title for fact in facts], ["MIXER", "VCF"])

    def test_scan_page_with_only_its_number_gives_no_section(self):
        """RQ-IDX-009: Given a scan page that reads "18", When extracted, Then no section comes from it, nor a title "18"."""
        with mock.patch.object(convert, "run", return_value=convert.Converted("ocr 1", True, ["18", "19\nKey mode"])):
            facts = documents.extract(self.file("a.pdf", OCR))[1:]
        self.assertEqual([(fact.pos, fact.title) for fact in facts], [("page 2", "Key mode")])

    def test_hexadecimal_parameter_is_also_a_row_fact(self):
        """RQ-IDX-001: Given a SysEx parameter table, When extracted, Then each parameter is a fact, message bytes are not."""
        page = "\n".join([
            convert.HEADING_MARKS[convert.MAJOR] + "PATCH PARAMETERS", "F0H   41H   36H   mcH", "00H-11H Patch name    In ASCII",
            "12H    Balance    00H-F7H", "1FH    Key assign    00H Poly 1", "04H Poly 2   05H Unison 2", "End of table"])
        with mock.patch.object(convert, "run", return_value=convert.Converted("tool 1", False, [page])):
            rows = [fact for fact in documents.extract(self.file("a.pdf")) if fact.kind == "row"]
        self.assertEqual([(fact.title, fact.text) for fact in rows], [
            ("PATCH PARAMETERS > 00H-11H Patch name", "00H-11H Patch name  In ASCII"),
            ("PATCH PARAMETERS > 12H Balance", "12H  Balance  00H-F7H"),
            ("PATCH PARAMETERS > 1FH Key assign", "1FH  Key assign  00H Poly 1\n04H Poly 2  05H Unison 2")])

    def test_manual_sections_have_their_real_parent(self):
        """RQ-IDX-001: Given the Vecoven manual, When extracted, Then sections of different chapters keep their own chapter."""
        facts = documents.extract(self.copy(MANUAL, PLAIN))
        titles = {(fact.pos, fact.title) for fact in facts}
        for expected in (("page 57", "d. SPECIFICATIONS > Dimensions"), ("page 42", "SECTION 7 - MIDI > Portamento"),
                         ("page 54", "INDIVIDUAL TONE PARAMETERS (IPR) > 22H LPF Cuttoff")):
            self.assertTrue(expected in titles, expected)

    def test_untitled_scan_takes_its_first_line_as_title(self):
        """RQ-IDX-009: Given a scan page without heading, When extracted, Then its title is its own first line."""
        pages = ["1. Tone Editing\nTurn the dial.", "Value of the filter\nfrom 0 to 99"]
        with mock.patch.object(convert, "run", return_value=convert.Converted("ocr 1", True, pages)):
            facts = documents.extract(self.file("a.pdf", OCR))[1:]
        self.assertEqual([fact.title for fact in facts], ["1. Tone Editing", "Value of the filter"])

    def test_long_section_is_split_without_loss(self):
        """RQ-IDX-001: Given a long section, When extracted, Then it gives several facts that hold all its lines."""
        lines = [f"line number {number} of the section" for number in range(200)]
        with mock.patch.object(convert, "run", return_value=convert.Converted("tool 1", False, ["\n".join(lines)])):
            facts = documents.extract(self.file("a.pdf"))[1:]
        self.assertGreater(len(facts), 1)
        self.assertEqual("\n".join(fact.text for fact in facts).split("\n"), lines)

    def test_scanned_page_carries_page_and_ocr_mark(self):
        """RQ-IDX-003, RQ-IDX-009: Given OCR text, When extracted, Then its facts have the page number and the OCR mark."""
        with mock.patch.object(convert, "run", return_value=convert.Converted("ocr 1", True, ["", "Range of DCO-1"])):
            fact = documents.extract(self.file("a.pdf", OCR))[1]
        self.assertEqual((fact.pos, fact.ocr), ("page 2", True))

    def test_real_photograph_is_read_by_ocr(self):
        """RQ-IDX-009: Given the PG-800 specification photograph, When converted, Then its text is found and marked OCR."""
        facts = documents.extract(self.copy("PG-800 owner manual/ftg-pg800-3.jpg", OCR))
        self.assertTrue(facts[-1].ocr)
        self.assertIn("PG-800", " ".join(fact.text for fact in facts))

    def test_scan_without_declared_language_is_an_error(self):
        """RQ-IDX-008: Given a scanned PDF whose source has no OCR language, When extracted, Then the run stops."""
        with self.assertRaises(ValueError):
            documents.extract(self.copy("JX-10 programming/Programming The Roland JX-8P - JX-10.pdf", PLAIN))

    def test_table_row_of_web_page_is_a_fact(self):
        """RQ-IDX-001: Given the SysEx page, When extracted, Then a parameter row has its group in its title."""
        facts = {fact.title: fact for fact in documents.extract(self.copy(HTML, PLAIN))}
        self.assertIn("F0,41,36,00,24,20,01,13,XX,F7", facts["DCO2 Tune"].text)
        self.assertRegex(facts["DCO2 Tune"].pos, r"^table 2 row \d+$")

    def test_row_source_gives_one_fact_per_line(self):
        """RQ-IDX-001: Given the PDF cheat sheet, When extracted, Then LPF Cutoff is a fact with its header and numbers."""
        fact = {fact.title: fact for fact in documents.extract(self.copy(CHEAT_SHEET, ROWS))}["LPF Cutoff"]
        self.assertIn("NRPN TONES A+B", fact.text)
        self.assertRegex(fact.text, r"LPF Cutoff\s+23\s+17\s+23\s+17\s+151\s+97\s+279\s+117")

    def test_configuration_and_generated_tables_are_plain_text(self):
        """RQ-IDX-001: Given a YAML file and a generated table, When extracted, Then their text is a fact."""
        for name in ("design-tokens.yaml", "font.inc"):
            with self.subTest(name):
                facts = documents.extract(self.file(name, data=b"glow: 3\nbloom: 0.5\n"))
                self.assertEqual([fact.text for fact in facts[1:]], ["glow: 3\nbloom: 0.5"])

    def test_plain_text_file_has_line_range(self):
        """RQ-IDX-003: Given a text file, When extracted, Then its fact gives its lines."""
        fact = documents.extract(self.file("a.txt", data="Été\r\nsecond".encode("cp1252")))[1]
        self.assertEqual((fact.pos, fact.text), ("lines 1-2", "Été\nsecond"))


if __name__ == "__main__":
    unittest.main()
