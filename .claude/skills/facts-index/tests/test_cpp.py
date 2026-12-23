"""C++ extractor tests: RQ-IDX-013 (DEC-IDX-009)."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

from factlib import code  # noqa: E402
from factlib.model import Source, SourceFile  # noqa: E402

HEADER = """#pragma once
namespace app::midi
{
    constexpr int DELAY = 20; // ms
    using Bytes = std::vector<int>;
    enum class Kind { None, Tone };

    /// Sends messages.
    /// One per tick.
    class Worker : public Base
    {
    public:
        explicit Worker(int delay);
        virtual ~Worker() = default;
        [[nodiscard]] const std::string& name() const { return _name; }
        void run(std::stop_token token) override;
        bool operator==(const Worker& other) const;
        struct State { int count = 0; };

    private:
        std::function<void(int)> _handler; ///< called back
        int _first = 0, _second;
    };

    template <typename T>
    T clamp(T value) { return value; }

    template <typename T>
    class Holder { T value; };

    namespace { int hidden(); }
}
"""
SOURCE = """#ifdef _WIN32
void windowsOnly() {}
#endif
namespace app::midi
{
    void Worker::run(std::stop_token token)
    {
        int local = 1;
    }
    std::unique_ptr<Worker> make() { return nullptr; }
}
SCENARIO("The worker sends " "in order", "[RQ-FMW-040]")
{
    GIVEN("a queue") { int inside = 1; }
}
TEST_CASE_METHOD(Fixture, "Devices are closed", "[RQ-MID-006]") { check(); }
"""


class CppTest(unittest.TestCase):
    """RQ-IDX-013."""

    def extract(self, name, text):
        """Extracts C++ text as {title: fact}, without the fact of the file (RQ-IDX-013)."""
        with tempfile.TemporaryDirectory() as folder:
            Path(folder, name).write_text(text, encoding="utf-8")
            return {fact.title: fact for fact in code.extract(SourceFile(Path(folder), name, Source("TST", "Test", ())))[1:]}

    def test_every_declaration_of_a_header_is_a_fact(self):
        """RQ-IDX-013: Given a header, When extracted, Then types, functions, fields, constants, aliases and values are facts."""
        facts = self.extract("a.hpp", HEADER)
        self.assertEqual({title: fact.kind for title, fact in facts.items()}, {
            "DELAY": "variable", "Bytes": "alias", "Kind": "enum", "Kind::None": "enum member", "Kind::Tone": "enum member",
            "Worker": "class", "Worker::Worker": "declaration", "Worker::~Worker": "function", "Worker::name": "function",
            "Worker::run": "declaration", "Worker::operator==": "declaration", "Worker::State": "struct",
            "Worker::State::count": "field", "Worker::_handler": "field", "Worker::_first": "field", "Worker::_second": "field",
            "clamp": "function", "Holder": "class", "Holder::value": "field", "hidden": "declaration"})

    def test_comments_and_lines_are_kept(self):
        """RQ-IDX-013: Given comments, When extracted, Then they are in the text and a class stops before its members."""
        facts = self.extract("a.hpp", HEADER)
        self.assertEqual((facts["Worker"].pos, facts["Worker"].text),
                         ("lines 8-23", "/// Sends messages.\n/// One per tick.\nclass Worker : public Base"))
        self.assertIn("///< called back", facts["Worker::_handler"].text)
        self.assertIn("template <typename T>", facts["clamp"].text)

    def test_definitions_have_their_body_and_no_local_variable(self):
        """RQ-IDX-013: Given a source file, When extracted, Then functions hold their body and local names are no facts."""
        facts = self.extract("a.cpp", SOURCE)
        self.assertIn("int local = 1;", facts["Worker::run"].text)
        self.assertEqual(set(facts), {"windowsOnly", "Worker::run", "make", "The worker sends in order", "Devices are closed"})

    def test_scenario_is_a_test_fact(self):
        """RQ-IDX-013: Given a SCENARIO, When extracted, Then its description is the title, with its tags and body in the text."""
        fact = self.extract("a.cpp", SOURCE)["The worker sends in order"]
        self.assertEqual((fact.kind, fact.pos), ("test", "lines 12-15"))
        self.assertIn("[RQ-FMW-040]", fact.text)
        self.assertIn('GIVEN("a queue")', fact.text)


if __name__ == "__main__":
    unittest.main()
