"""Structured extractor tests: RQ-IDX-001, RQ-IDX-003, RQ-IDX-005, RQ-IDX-006 (DEC-IDX-005)."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

from factlib import code, sheet, sysex  # noqa: E402
from factlib.model import Source, SourceFile  # noqa: E402

FACTS = Path(__file__).resolve().parents[4] / "agnos-process" / "0.facts"
SOURCE = Source("TST", "Test source", ())
MODEL = "softwares/GB800/PG-800 Emulator/Model/"
SHEET = "vecoven/Super JX Vecoven 3.X NRPN sheet.ods"


def by_title(extract, name, root=FACTS):
    """Extracts one file as {title: fact} (RQ-IDX-001)."""
    return {fact.title: fact for fact in extract(SourceFile(root, name, SOURCE))}


class CodeTest(unittest.TestCase):
    """RQ-IDX-005."""

    def test_constant_has_qualified_name_lines_and_comment(self):
        """RQ-IDX-005: Given JXToneConstants.cs, When extracted, Then a constant has its name, value, lines and comments."""
        facts = by_title(code.extract, MODEL + "JXToneConstants.cs")
        channel = facts["JXToneConstants.CHANNEL_NUMBER_POSITION"]
        self.assertEqual((channel.kind, channel.pos), ("field", "lines 46-47"))
        self.assertIn("CHANNEL_NUMBER_POSITION = 3;", channel.text)
        self.assertIn("channel number position", channel.text)
        self.assertIn('// tone "A"', facts["JXToneConstants.DEFAULT_PATCH_GROUP"].text)

    def test_comment_of_previous_line_is_not_taken(self):
        """RQ-IDX-005: Given a constant with a trailing comment, When the next is extracted, Then it leaves that comment out."""
        facts = by_title(code.extract, MODEL + "JXToneConstants.cs")
        self.assertNotIn('tone "A"', facts["JXToneConstants.DEFAULT_CHANNEL_NUMBER"].text)

    def test_every_declaration_kind_is_extracted(self):
        """RQ-IDX-005: Given each kind of declaration, When extracted, Then each one is a fact."""
        with tempfile.TemporaryDirectory() as folder:
            Path(folder, "a.cs").write_text(
                "namespace N { class C { int x, y; public int P { get; set; } C() {} void M(int a) {} void M() {}\n"
                "enum E { One, Two } } interface I { } struct S { } delegate void D(); }", encoding="utf-8")
            facts = list(code.extract(SourceFile(Path(folder), "a.cs", SOURCE)))
        titles = [fact.title for fact in facts]
        for title in ("C", "C.x", "C.y", "C.P", "C.C", "C.M", "C.E", "C.E.One", "C.E.Two", "I", "S", "D"):
            self.assertIn(title, titles)
        self.assertEqual(titles.count("C.M"), 2)


class SysexTest(unittest.TestCase):
    """RQ-IDX-006."""

    def test_patch_file_gives_one_decoded_fact(self):
        """RQ-IDX-006: Given FLUTE.SYX, When extracted, Then its fact holds name, operation, format byte, group and size."""
        fact, = sysex.extract(SourceFile(FACTS, "patches/Others/jcb/FLUTE.SYX", SOURCE))
        self.assertEqual((fact.title, fact.pos), ("FLUTE", "bytes 0-77"))
        for part in ("operation 35", "format 21", "group 01", "78 bytes"):
            self.assertIn(part, fact.text)

    def test_repeated_messages_are_counted(self):
        """RQ-IDX-006: Given test.syx with parameter messages only, When extracted, Then they are counted, without a name."""
        fact, = sysex.extract(SourceFile(FACTS, "patches/Others/jcb/test.syx", SOURCE))
        self.assertEqual(fact.title, "test.syx")
        self.assertIn("44 x operation 36", fact.text)


class SheetTest(unittest.TestCase):
    """RQ-IDX-001, RQ-IDX-003."""

    def test_row_holds_every_number_with_its_column(self):
        """RQ-IDX-001: Given the row DCO 1 Range, When extracted, Then CC 0 and NRPN 0, 128 and 256 are in one fact."""
        fact = by_title(sheet.extract, SHEET)["DCO 1 Range"]
        for part in ("CONTROL CHANGE DEC=00", "NRPN UPPER/TONE A DEC=00", "NRPN LOWER/TONEB DEC=128", "NRPN TONES A+B DEC=256"):
            self.assertIn(part, fact.text)
        self.assertRegex(fact.pos, r"^sheet Feuille1 row \d+$")


if __name__ == "__main__":
    unittest.main()
