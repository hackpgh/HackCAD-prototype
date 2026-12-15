"""Every test has one label, and the core tests are free of Qt (R-APP-902 TC-1, TC-2)."""
import json
import os
import subprocess
import unittest
from pathlib import Path

from no_qt import qt_libraries

ROOT = Path(__file__).resolve().parents[2]
LABELS = {"core", "shell", "acceptance", "build"}


class Labels(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        listing = subprocess.run([os.environ["CTEST"], "--test-dir", os.environ["BUILD_DIR"], "-C",
                                  os.environ.get("CONFIG") or "Debug", "--show-only=json-v1"],
                                 check=True, capture_output=True, text=True).stdout
        cls.tests = {}
        for test in json.loads(listing)["tests"]:
            labels = next((p["value"] for p in test.get("properties", []) if p["name"] == "LABELS"), [])
            cls.tests[test["name"]] = (set(labels), test.get("command", []))

    def test_every_test_has_exactly_one_label(self):
        for name, (labels, _) in self.tests.items():
            self.assertEqual(len(labels), 1, name)
            self.assertLessEqual(labels, LABELS, name)

    def test_core_programs_do_not_load_qt(self):
        programs = {command[0] for labels, command in self.tests.values() if labels == {"core"}}
        self.assertTrue(programs)
        for program in programs:
            self.assertEqual(qt_libraries(program), [], program)

    def test_title_test_is_googletest(self):
        self.assertEqual([n for n in self.tests if n.startswith("title.")], ["title.names_the_app"])
        for path in (ROOT / "tests" / "core").rglob("*"):
            if path.suffix in (".cpp", ".h"):
                self.assertNotIn("QtTest", path.read_text(encoding="utf-8"), str(path))


if __name__ == "__main__":
    unittest.main()
