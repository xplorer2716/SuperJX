"""Markdown extractor tests: RQ-IDX-003, RQ-IDX-012 (DEC-IDX-008)."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

from factlib import markdown  # noqa: E402
from factlib.model import Source, SourceFile  # noqa: E402

DOCUMENT = """# RQ-FMW - Framework

Scope text.

## Transmit worker

- **RQ-FMW-040** - While running, the worker shall scan.
  - *Amended*: one message for each tick.
- **RQ-FMW-041** - When it stops, the queue shall be cleared.

### DEC-FMW-001: Queue

```bash
# not a title
- **RQ-FMW-099** - not an item
```
- plain item
"""


class MarkdownTest(unittest.TestCase):
    """RQ-IDX-012."""

    def extract(self, text):
        """Extracts a document, without the fact of the file (RQ-IDX-012)."""
        with tempfile.TemporaryDirectory() as folder:
            Path(folder, "a.md").write_bytes(text.encode("utf-8"))
            return markdown.extract(SourceFile(Path(folder), "a.md", Source("TST", "Test", ())))[1:]

    def test_sections_and_identified_items_are_facts(self):
        """RQ-IDX-012: Given titles and identified items, When extracted, Then each is a fact with its whole text and lines."""
        facts = {fact.title: fact for fact in self.extract(DOCUMENT)}
        self.assertEqual(list(facts), [
            "RQ-FMW - Framework", "RQ-FMW - Framework > Transmit worker > RQ-FMW-040",
            "RQ-FMW - Framework > Transmit worker > RQ-FMW-041", "Transmit worker > DEC-FMW-001: Queue"])
        item = facts["RQ-FMW - Framework > Transmit worker > RQ-FMW-040"]
        self.assertEqual((item.kind, item.pos), ("item", "lines 7-8"))
        self.assertIn("one message for each tick", item.text)

    def test_code_block_opens_nothing(self):
        """RQ-IDX-012: Given a code block with "#" and an identifier, When extracted, Then it stays in its section."""
        last = self.extract(DOCUMENT)[-1]
        self.assertIn("# not a title", last.text)
        self.assertIn("RQ-FMW-099", last.text)
        self.assertIn("- plain item", last.text)
        self.assertEqual(last.pos, "lines 13-17")

    def test_long_section_keeps_exact_line_ranges(self):
        """RQ-IDX-003: Given a long section, When extracted, Then its parts follow each other without loss."""
        lines = [f"line number {number} of the text" for number in range(200)]
        facts = self.extract("# Title\r\n" + "\r\n".join(lines) + "\r\n")
        self.assertGreater(len(facts), 1)
        self.assertEqual("\n".join(fact.text for fact in facts).split("\n"), lines)
        self.assertEqual((facts[0].pos.split("-")[0], facts[-1].pos.split("-")[1]), ("lines 2", "201"))


if __name__ == "__main__":
    unittest.main()
