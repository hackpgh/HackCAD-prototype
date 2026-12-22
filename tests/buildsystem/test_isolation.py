"""Tests can run side by side: whatever measures a time, draws or uses a shared folder runs alone (A-TEST-1).

cmake/HackCADAlone.cmake reads that from the sources when the build is configured. This check reads them again, now and for every
test there is, so that neither an old configuration nor a test registered in another way goes unnoticed."""
import os
import re
import unittest
from pathlib import Path

from ctest_listing import tests_of_this_build

ROOT = Path(__file__).resolve().parents[2]
RULES = dict(re.findall(r'^set\(HACKCAD_(\w+) "(.+)"\)$', (ROOT / "cmake" / "HackCADAlone.cmake").read_text(encoding="utf-8"), re.M))
RULES = {name: rule.replace("\\\\", "\\") for name, rule in RULES.items()}
AGAIN = "configure the build again; if that does not help, the test needs RUN_SERIAL"
CASE = re.compile(r"^\s*TEST(?:_[FP])?\(\s*(\w+)\s*,\s*(\w+)\s*\)", re.M)


def text_with_headers(file, seen):
    if file in seen or not file.is_file():
        return ""
    seen.add(file)
    text = file.read_text(encoding="utf-8")
    return text + "".join(text_with_headers((file.parent / header).resolve(), seen) for header in re.findall(r'^#include "([^"]+)"', text, re.M))


def why_alone(files):
    """Which rules the sources of a test match."""
    seen = set()
    text = "".join(text_with_headers(Path(file).resolve(), seen) for file in files)
    return {name for name, rule in RULES.items() if re.search(rule, text)}


class Isolation(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tests = tests_of_this_build()
        lines = (Path(os.environ["BUILD_DIR"]) / "tests" / "test_programs.txt").read_text(encoding="utf-8").splitlines()
        cls.sources = {program: files for program, *files in (line.split(";") for line in lines)}

    def of(self, label):
        return [one for one in self.tests if label in one.properties.get("LABELS", [])]

    def test_the_rules_are_read(self):
        self.assertEqual(set(RULES), {"TIMES", "DRAWS", "SHARES"})
        tests = ROOT / "tests"
        self.assertEqual(why_alone([tests / "shell" / "viewport_window_test.cpp"]), {"TIMES", "DRAWS"})
        self.assertEqual(why_alone([tests / "shell" / "viewport_label_test.cpp"]) & {"DRAWS"}, {"DRAWS"})  # through a header
        self.assertEqual(why_alone([tests / "shell" / "settings_test.cpp"]), set())

    def test_shell_tests_that_need_it_run_alone(self):
        # Every screen is looked at by several runs of one program (hackcad_add_sharded_test): those that draw take turns.
        sharded = {test.program for test in self.tests if "HACKCAD_TEST_SHARD" in test.environment}
        self.assertEqual(sharded, {"screens_test", "appearance_test", "idle_test", "screen_words_test"} & set(self.sources))
        wrong = []
        for test in self.of("shell") + self.of("acceptance"):
            if test.runs_alone:
                continue
            if test.program in sharded:
                fine = test.draws_alone or test.environment.get("HACKCAD_TEST_SHARD", "").startswith("plain ")
            elif test.program in self.sources:
                fine = not why_alone(self.sources[test.program])
            else:
                fine = test.name == "shell.screens_folder"  # which only empties a folder, before the tests that write there
            if not fine:
                wrong.append(test.name)
        self.assertEqual(wrong, [], AGAIN)

    def test_core_cases_that_need_it_run_alone(self):
        alone = {}
        for test in self.of("core"):  # of a case with parameters, fixture/sketch_drags.keep_the_rules/7, the middle is in the source
            parts = test.name.split("/")
            name = parts[1] if len(parts) == 3 else parts[0]
            alone[name] = alone.get(name, True) and test.runs_alone
        found, wrong = 0, []
        for files in self.sources.values():
            for file in files:
                cases = [".".join(one) for one in CASE.findall(Path(file).read_text(encoding="utf-8"))]
                needs = "TIMES" in why_alone([file])
                for case in cases:
                    found += case in alone
                    if needs and not alone.get(case, True):
                        wrong.append(case)
        self.assertEqual(wrong, [], AGAIN)
        self.assertEqual(found, len(alone), "a case whose source is not known")
        self.assertGreater(sum(alone.values()), 0)
        self.assertLess(sum(alone.values()), len(alone) / 2)

    def test_what_builds_in_this_folder_runs_alone(self):
        for test in self.of("build"):
            script = Path(test.command[-1]) if test.command else Path()
            if script.suffix == ".py" and re.search(r'"--build", *os\.environ\["BUILD_DIR"\]|"--build", *str\(BUILD\)', script.read_text(encoding="utf-8")):
                self.assertTrue(test.runs_alone, test.name)


if __name__ == "__main__":
    unittest.main()
