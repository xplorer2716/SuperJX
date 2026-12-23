"""Fact search tests: RQ-IDX-003, RQ-IDX-007, RQ-IDX-009, RQ-IDX-011, RQ-IDX-015 (DEC-IDX-002, DEC-IDX-011)."""
import contextlib
import io
import json
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "search_facts.py"
sys.path.insert(0, str(SCRIPT.parent))

import search_facts  # noqa: E402

REAL_ROOT = Path(__file__).resolve().parents[4] / "agnos-process" / "0.facts"
MAX_SECONDS = 1.0
QUERIES = ["cutoff NRPN", "DCO-1 range", "bulk dump", "portamento time", "split point", "FLUTE", "chorus", "env 2 attack",
           "MIDI channel", "aftertouch", "program change", "tone name", "group number upper", "resonance", "arpeggiator",
           "CHANNEL_NUMBER_POSITION", "firmware 3.14", "key mode", "enveloppe", "FACT-NRS-002"]


def fact(number, title, text, **changes):
    """One registry line (RQ-IDX-007)."""
    return {"id": f"FACT-TST-{number:03d}", "status": "active", "src": "a.pdf", "key": str(number), "pos": f"page {number}",
            "kind": "section", "title": title, "text": text, "ocr": False, **changes}


class SearchTest(unittest.TestCase):
    """RQ-IDX-003, RQ-IDX-007, RQ-IDX-009."""

    def setUp(self):
        """Creates a small registry (RQ-IDX-007)."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        (self.root / "_index").mkdir()
        self.facts = [
            fact(1, "LPF Cuttoff", "22H  value"), fact(2, "DCO 1 Range", "NRPN 128"), fact(3, "Panel", "DCO range " + "x " * 900, ocr=True),
            fact(4, "Old", "removed words", status="retired"), fact(5, "ToneNamePosition", "code"),
            fact(6, "Range table", "same row"), fact(7, "Range table", "same row", src="b.pdf")]
        self.write()
        sources = [{"tri": "TST", "title": "Test", "paths": []}, {"tri": "REF", "title": "Other", "paths": [], "reference": True}]
        (self.root / "_index" / "sources.json").write_text(json.dumps(sources), encoding="utf-8")

    def write(self):
        """Writes the registry (DEC-IDX-001)."""
        lines = "".join(json.dumps(line) + "\n" for line in self.facts)
        (self.root / "_index" / "facts.jsonl").write_text(lines, encoding="utf-8")

    def search(self, *arguments):
        """Runs the search and gives its output (RQ-IDX-007)."""
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            self.code = search_facts.main(["--root", str(self.root), *arguments])
        return output.getvalue()

    def test_result_shows_identifier_source_and_position(self):
        """RQ-IDX-003, RQ-IDX-007: Given a keyword, When searched, Then identifier, source, position and excerpt are shown."""
        output = self.search("NRPN")
        for part in ("FACT-TST-002", "a.pdf", "page 2", "DCO 1 Range", "NRPN 128"):
            self.assertIn(part, output)

    def test_writing_variants_find_the_same_fact(self):
        """RQ-IDX-007: Given "DCO 1", "DCO-1", "dco1", "cutoff" or "tone name", When searched, Then the fact is found."""
        for query, number in (("DCO-1", 2), ("dco1", 2), ("DCO 1", 2), ("cutoff", 1), ("tone name", 5)):
            self.assertIn(f"FACT-TST-00{number}", self.search(query), query)

    def test_words_never_met_together_still_give_results(self):
        """RQ-IDX-007: Given words that no fact holds together, When searched, Then facts with some of them are given and it is said."""
        output = self.search("cutoff", "NRPN")
        self.assertIn("FACT-TST-001", output)
        self.assertIn("FACT-TST-002", output)
        self.assertIn("no fact holds all the words", output)

    def test_identifier_gives_the_full_text(self):
        """RQ-IDX-007, RQ-IDX-009: Given an identifier, When asked, Then the whole text is shown, with the OCR mark."""
        output = self.search("FACT-TST-003")
        self.assertIn("x " * 899 + "x", output)
        self.assertIn("OCR", output)
        self.assertNotIn("x " * 899 + "x", self.search("panel"))

    def test_retired_fact_is_shown_only_by_identifier(self):
        """RQ-IDX-007: Given a retired fact, When asked by identifier, Then it is said to be retired; keywords ignore it."""
        self.assertIn("RETIRED", self.search("FACT-TST-004"))
        self.assertNotIn("FACT-TST-004", self.search("removed"))

    def test_nothing_found_gives_exit_code_1(self):
        """RQ-IDX-007: Given an unknown word or identifier, When searched, Then it is said and the exit code is 1."""
        for query in ("zzz", "FACT-TST-999", "???"):
            self.assertIn("nothing found", self.search(query))
            self.assertEqual(self.code, 1)

    def test_same_content_is_shown_once(self):
        """RQ-IDX-007: Given two facts with the same content, When searched, Then one is shown and names the other."""
        output = self.search("table")
        self.assertIn("same content: FACT-TST-007", output)
        self.assertEqual(output.count("same row"), 1)

    def test_results_are_limited_and_filtered(self):
        """RQ-IDX-007: Given a limit or a source, When searched, Then the results respect it and the total is told."""
        self.facts += [fact(number, "Filter", f"filter {number}") for number in range(10, 30)]
        self.write()
        self.assertEqual(self.search("filter").count("FACT-TST-0"), 10)
        self.assertIn("10 of 20", self.search("filter"))
        self.assertEqual(self.search("--limit", "3", "filter").count("FACT-TST-0"), 3)
        self.assertIn("nothing found", self.search("--source", "ABC", "filter"))

    def test_reference_project_is_searched_only_on_request(self):
        """RQ-IDX-015: Given a reference project, When searched, Then its facts are only counted, unless they are asked for."""
        self.facts += [fact(8, "Filter", "filter"), fact(9, "Filter", "filter queue", id="FACT-REF-001")]
        self.write()
        output = self.search("filter")
        self.assertIn("FACT-TST-008", output)
        self.assertNotIn("FACT-REF-001", output)
        self.assertIn("1 result in the reference projects", output)
        self.assertIn("1 result in the reference projects", self.search("queue"))
        self.assertEqual(self.code, 1)
        for option in (["--reference"], ["--source", "REF"]):
            output = self.search(*option, "filter")
            self.assertIn("FACT-REF-001", output)
            self.assertNotIn("FACT-TST-008", output)
        self.assertIn("filter queue", self.search("FACT-REF-001"))

    def test_changed_registry_rebuilds_the_cache(self):
        """RQ-IDX-007: Given a built cache, When the registry changes, Then the new fact is found and one cache remains."""
        self.search("NRPN")
        self.facts.append(fact(8, "Vibrato", "new"))
        self.write()
        self.assertIn("FACT-TST-008", self.search("vibrato"))
        self.assertEqual(len(list((self.root / "_index" / "cache").iterdir())), 1)


@unittest.skipUnless((REAL_ROOT / "_index" / "facts.jsonl").exists(), "the full index is not built")
class RealIndexTest(unittest.TestCase):
    """RQ-IDX-007, RQ-IDX-011."""

    def run_search(self, query):
        """Runs the command line as an agent does (RQ-IDX-011)."""
        return subprocess.run([sys.executable, str(SCRIPT), "--root", str(REAL_ROOT), query], capture_output=True, encoding="utf-8")

    def test_cutoff_nrpn_finds_the_sheet_row(self):
        """RQ-IDX-007: Given the index, When "cutoff NRPN" is searched, Then the NRPN sheet row LPF Cutoff is in the results."""
        self.assertRegex(self.run_search("cutoff NRPN").stdout, r"FACT-NRS-\d+ .*LPF Cutoff")

    def test_reference_projects_do_not_hide_the_jx10(self):
        """RQ-IDX-015: Given the Xplorer sources, When a JX-10 word is searched, Then no result comes from Xplorer."""
        for query in ("MIDI channel", "display", "patch name"):
            output = self.run_search(query).stdout
            self.assertRegex(output, r"(?m)^FACT-(?!XP)", query)
            self.assertNotRegex(output, r"(?m)^FACT-XP", query)
            self.assertIn("in the reference projects", output, query)

    def test_each_query_takes_less_than_one_second(self):
        """RQ-IDX-011: Given a built cache, When 20 queries run one after the other, Then each takes less than 1 second."""
        self.run_search("chorus")
        for query in QUERIES:
            start = time.perf_counter()
            result = self.run_search(query)
            self.assertLess(time.perf_counter() - start, MAX_SECONDS, query)
            self.assertEqual(result.returncode, 0, query + result.stderr)


if __name__ == "__main__":
    unittest.main()
