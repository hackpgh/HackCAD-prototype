"""Accepting pictures and listing a run (R-APP-907 TC-4, C6-C8), on a made-up output folder."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools" / "baselines.py"
SETUP = {"os": "linux", "qt": "6.12.1", "graphics": "llvmpipe (processor)", "font": "Noto Sans 13 px"}


def step(folder, name, checks="passed", picture="not accepted", system="linux"):
    (folder / f"{name}.new.png").write_bytes(b"picture of " + name.encode())
    report = {"step": name, "title": "A step", "start": "start screen", "checks": checks, "picture": picture,
              "setup": dict(SETUP, os=system)}
    if checks != "passed":
        report["failure"] = f"{name}: SCR-SHELL-01.E5 — expected Model workspace, actual Start screen"
    (folder / f"{name}.json").write_text(json.dumps(report), encoding="utf-8")


class Baselines(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.run_folder = Path(self.temporary.name) / "acceptance"
        self.baselines = Path(self.temporary.name) / "baselines"
        self.run_folder.mkdir()
        step(self.run_folder, "S7.01")
        step(self.run_folder, "S2.01", checks="failed")
        step(self.run_folder, "S8.01", system="windows")

    def tearDown(self):
        self.temporary.cleanup()

    def tool(self, *arguments):
        return subprocess.run([sys.executable, str(TOOL), *arguments], capture_output=True, text=True)

    def accept(self, which, system="linux"):
        return self.tool("accept", which, "--os", system, "--from", str(self.run_folder), "--to", str(self.baselines))

    def test_accepting_copies_the_picture_and_its_setup(self):
        done = self.accept("S7.01")
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertEqual((self.baselines / "linux" / "S7.01.png").read_bytes(), b"picture of S7.01")
        self.assertEqual(json.loads((self.baselines / "linux" / "S7.01.json").read_text())["setup"], SETUP)

    def test_a_step_whose_checks_failed_is_refused_and_nothing_is_written(self):
        done = self.accept("S2.01")
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("state checks failed", done.stderr)
        self.assertFalse(self.baselines.exists())

    def test_a_picture_of_another_system_is_refused(self):
        done = self.accept("S8.01")
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("taken on windows, not linux", done.stderr)
        self.assertFalse(self.baselines.exists())

    def test_all_accepts_nothing_when_one_step_is_refused(self):
        self.assertNotEqual(self.accept("all").returncode, 0)
        self.assertFalse(self.baselines.exists())

    def test_a_step_the_run_did_not_have_is_refused(self):
        done = self.accept("S9.01")
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("no result of this step", done.stderr)

    def test_the_report_lists_what_is_not_accepted(self):
        done = self.tool("report", str(self.run_folder))
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertIn("| S7.01 A step | passed | not accepted |", done.stdout)
        self.assertIn("expected Model workspace, actual Start screen", done.stdout)
        self.assertIn("Not accepted: S2.01, S7.01, S8.01", done.stdout)

    def test_the_readme_describes_the_accept_command(self):
        command = "python3 tools/baselines.py accept S7.01 --os linux --from"
        self.assertIn(command, (ROOT / "README.md").read_text(encoding="utf-8"))
        self.assertIn(command, (ROOT / "tests" / "acceptance" / "baselines" / "README.md").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
