"""tools/run_tests.py: how many tests run side by side."""
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from run_tests import PRESETS, of_this_computer, side_by_side


class RunTests(unittest.TestCase):
    def test_half_of_the_processors_at_most(self):
        self.assertEqual([side_by_side(n) for n in (1, 2, 3, 4, 8, 18)], [1, 1, 1, 2, 4, 9])

    def test_what_others_use_is_left_to_them(self):
        self.assertEqual([side_by_side(18, busy) for busy in (5, 12, 17.5, 40)], [9, 6, 1, 1])
        self.assertGreaterEqual(of_this_computer(), 1)

    def test_the_presets_exist_and_run_one_after_the_other(self):
        presets = {p["name"]: p for p in json.loads((ROOT / "CMakePresets.json").read_text(encoding="utf-8"))["testPresets"]}
        for name in PRESETS.values():
            self.assertNotIn("jobs", presets[name].get("execution", {}))


if __name__ == "__main__":
    unittest.main()
