#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Checks of the user manual that need neither Pandoc nor Typst (RQ-DOC-009, RQ-DOC-010)."""
import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "manual"))
import build_manual  # noqa: E402  the folder comes first

FOLDER = pathlib.PurePosixPath("docs/manual")

# Texts of the program that the manual quotes (RQ-DOC-009)
QUOTED = ["Controller input", "Control channel", "Input", "Output", "Settings...", "Playing channel", "Same as control channel",
          "Delay between messages", "Send sound", "About SuperJX...", "No input", "No output", "FAILED", "Confirm the loss of edits", " is in use", " cannot be opened",
          " is missing", " was disconnected", "NOT SENT: NEEDS SYSEX", "LOWER [B]", "UPPER [A]", "COPY", "LINK", "UP", "DOWN", "SYSEX", "OK"]


class Source(unittest.TestCase):
    """The manual of the project (RQ-DOC-009)."""

    def setUp(self):
        self.text = (ROOT / build_manual.SOURCE).read_text(encoding="utf-8")

    def test_given_the_manual_then_its_pictures_and_links_exist(self):
        """RQ-DOC-010"""
        build_manual.check_links(self.text)
        text = build_manual.with_markdown_pictures(self.text)
        self.assertNotIn("<img", text)
        self.assertEqual(9, len(build_manual.pictures_of(text, FOLDER, ROOT)))

    def test_given_a_text_of_the_interface_then_the_program_has_it(self):
        """RQ-DOC-009"""
        program = "\n".join(path.read_text(encoding="utf-8") for path in sorted((ROOT / "src" / "plugin").rglob("*.[ch]pp")))
        for quoted in QUOTED:
            with self.subTest(quoted):
                self.assertTrue(quoted.strip() in self.text, "not in the manual")
                self.assertTrue(f'"{quoted}"' in program, "not in the program")


    def test_given_the_manual_then_its_title_is_first_and_every_word_of_the_index_is_found(self):
        """RQ-DOC-009, RQ-DOC-010"""
        self.assertEqual("# SuperJX User Manual", next(line for line in self.text.split("\n") if line.startswith("#")))
        marked = build_manual.with_index_marks(self.text)
        for word in build_manual.INDEX:
            with self.subTest(word):
                self.assertIn(f'#metadata("{word}")', marked)


class Index(unittest.TestCase):
    """Marks of the index (RQ-DOC-010)."""

    def setUp(self):
        self.mark = build_manual.mark_of("NRPN")

    def test_given_a_word_twice_in_a_chapter_then_it_is_marked_once(self):
        """RQ-DOC-010"""
        text = "## One\n\nUse NRPN.\nNRPN again.\n\n```\nNRPN\n```\n\n## Other\n\nNRPN there."
        self.assertEqual(text.replace("Use NRPN.", f"Use {self.mark}NRPN.").replace("NRPN there.", f"{self.mark}NRPN there."),
                         build_manual.with_index_marks(text))

    def test_given_a_word_in_a_title_then_the_next_line_has_the_mark(self):
        """RQ-DOC-010"""
        self.assertEqual(f"## NRPN\n\n1. {self.mark}First line.\nNRPN.", build_manual.with_index_marks("## NRPN\n\n1. First line.\nNRPN."))

    def test_given_a_word_in_a_table_then_its_row_has_the_mark(self):
        """RQ-DOC-010"""
        self.assertEqual(f"| A | B |\n|---|---|\n| {self.mark}NRPN | none |",
                         build_manual.with_index_marks("| A | B |\n|---|---|\n| NRPN | none |"))


class Faults(unittest.TestCase):
    """What the command refuses (RQ-DOC-010)."""

    def test_given_a_missing_picture_then_it_is_named(self):
        """RQ-DOC-010"""
        with tempfile.TemporaryDirectory() as root:
            with self.assertRaisesRegex(build_manual.ManualError, "images/none.svg"):
                build_manual.pictures_of("![Nothing](images/none.svg)", FOLDER, pathlib.Path(root))

    def test_given_a_picture_with_a_width_then_the_pdf_has_it_too(self):
        """RQ-DOC-010"""
        self.assertEqual("![A menu](images/menu.png)",
                         build_manual.with_markdown_pictures('<img alt="A menu" src="images/menu.png" width="300">'))

    def test_given_a_link_to_a_missing_chapter_then_it_is_named(self):
        """RQ-DOC-010"""
        build_manual.check_links("# What is a port?\n\nSee [there](#what-is-a-port).")
        with self.assertRaisesRegex(build_manual.ManualError, "#nowhere"):
            build_manual.check_links("# Here\n\nSee [there](#nowhere).")

    def test_given_a_picture_then_typst_finds_it_from_the_root(self):
        """RQ-DOC-010, DEC-DOC-007"""
        with tempfile.TemporaryDirectory() as name:
            root = pathlib.Path(name)
            (root / "docs/images").mkdir(parents=True)
            (root / "docs/manual").mkdir()
            (root / "docs/images/one.jpg").write_bytes(b"")
            self.assertEqual("![One](/docs/images/one.jpg)",
                             build_manual.with_root_pictures("![One](../images/one.jpg)", FOLDER, root))


if __name__ == "__main__":
    unittest.main()
