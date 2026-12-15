"""The tutorial scripts act as a member would and read only with hc_query (R-APP-906 C2, C7).

A script sees the Driver and nothing else: it names controls, clicks, types and chooses, and asks for views of the
project. These checks keep it that way, so a script cannot reach the window's insides, the core's commands or the
project object around the Driver.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = ROOT / "tests" / "acceptance" / "tutorials"
DRIVER = ROOT / "tests" / "acceptance" / "harness" / "driver.cpp"
ALLOWED = {'"../harness/driver.h"', '"tutorials.h"'}
FORBIDDEN = ["hc_", "Project", "findChild", "execute", "QApplication", "sendEvent", "postEvent", "QMetaObject",
             "setProperty", "invokeMethod", "emit", "#define"]


class Scripts(unittest.TestCase):
    def scripts(self):
        found = [path for path in SCRIPTS.glob("*.cpp") if path.name != "tutorials.cpp"]
        self.assertGreaterEqual(len(found), 4)
        return found

    def test_scripts_include_only_the_driver(self):
        for path in self.scripts():
            for included in re.findall(r"#include\s+(\S+)", path.read_text(encoding="utf-8")):
                self.assertIn(included, ALLOWED, f"{path.name} includes {included}")

    def test_scripts_use_nothing_around_the_driver(self):
        for path in self.scripts():
            text = re.sub(r"//.*", "", path.read_text(encoding="utf-8"))
            for word in FORBIDDEN:
                self.assertNotIn(word, text, f"{path.name} uses {word}")

    def test_the_driver_reads_the_project_only_with_hc_query(self):
        text = re.sub(r"//.*", "", DRIVER.read_text(encoding="utf-8"))
        self.assertIn("m_project.query(", text)
        self.assertEqual(set(re.findall(r"\bhc_\w+", text)) - {"hc_query"}, set())  # named in a message only
        self.assertEqual(re.findall(r"m_project\.(\w+)", text), ["query"] * text.count("m_project.query("))


if __name__ == "__main__":
    unittest.main()
