"""The copy of the design that the mockup check reads (R-APP-915 C4, C6), made from a small design of its own."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parents[2] / "tools" / "screen_clauses.py"

SHARED = """struct Window: View {
  var numbered: Bool = false
  var body: some View { MenuBar { }.id(numbered ? "E1" : "menu"); Footer() }
}
struct Footer: View {
  var body: some View { Label("Saved").id("E2") }
}
struct Unused: View {
  var body: some View { Label("").id("E4") }
}
"""
SCREEN = """---
title: Trial screen
---

E1: Menu bar "File" | — | the top
E2: Status "Saved" | the project |
  bottom edge
E3: "Create" button | — | primary
E4: "Section on" chip | — | only while the panel is closed
S1: state empty: → "Nothing yet"
"""


class ScreenClauses(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.docs, self.data = Path(folder.name) / "docs", Path(folder.name) / "data"
        self.write("docs/design/mockups/hackcad/shell.mockitdown", SHARED)
        self.write("docs/design/screens/SCR-TRIAL-01/screen.md", SCREEN)
        self.write("docs/design/screens/SCR-TRIAL-01/mockup.mockitdown",
                   'Window(numbered: true) { PushButton("Create").id("E3") }\n')
        self.write("data/built.json", '{"SCR-TRIAL-01": {}}')

    def write(self, name, text):
        path = self.docs.parent / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")

    def run_tool(self, *options, docs=None):
        done = subprocess.run([sys.executable, str(TOOL), "--docs", str(docs or self.docs), "--data", str(self.data), *options],
                              capture_output=True, text=True, encoding="utf-8")
        return done.returncode, done.stdout + done.stderr

    def screen(self):
        self.assertEqual(self.run_tool(), (0, ""))
        return json.loads((self.data / "clauses.json").read_text(encoding="utf-8"))["SCR-TRIAL-01"]

    def test_copies_the_clauses_and_names_those_without_a_picture(self):
        screen = self.screen()
        self.assertEqual(screen["title"], "Trial screen")
        self.assertEqual(list(screen["clauses"]), ["E1", "E2", "E3", "E4"])
        self.assertEqual(screen["clauses"]["E2"], 'Status "Saved" | the project | bottom edge')
        self.assertEqual(screen["not_in_mockup"], ["E4"])

    def test_shared_window_counts_only_when_it_marks_its_parts(self):
        self.write("docs/design/screens/SCR-TRIAL-01/mockup.mockitdown", 'Window { PushButton("Create").id("E3") }\n')
        self.assertEqual(self.screen()["not_in_mockup"], ["E1", "E4"])

    def test_check_notices_a_changed_clause(self):
        self.screen()
        self.assertEqual(self.run_tool("--check"), (0, ""))
        self.write("docs/design/screens/SCR-TRIAL-01/screen.md", SCREEN.replace("Create", "Make"))
        code, output = self.run_tool("--check")
        self.assertEqual(code, 1)
        self.assertIn("SCR-TRIAL-01", output)

    def test_without_the_design_the_check_is_skipped_and_writing_fails(self):
        nowhere = self.docs / "nowhere"
        self.assertEqual(self.run_tool("--check", docs=nowhere)[0], 77)
        self.assertEqual(self.run_tool(docs=nowhere)[0], 1)

    def test_unknown_screen_is_named(self):
        self.write("data/built.json", '{"SCR-TRIAL-09": {}}')
        code, output = self.run_tool()
        self.assertEqual(code, 1)
        self.assertIn("SCR-TRIAL-09", output)


if __name__ == "__main__":
    unittest.main()
