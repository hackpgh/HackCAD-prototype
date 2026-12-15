"""The comparison of a benchmark's median with its baseline (R-SKT-004 TC-2)."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def compare(median, baseline=8.0):
    with tempfile.TemporaryDirectory() as folder:
        results = Path(folder) / "results"
        results.mkdir()
        (results / "sketch_drag_200.json").write_text(
            json.dumps({"benchmark": "sketch_drag_200", "median_ms": median, "p95_ms": median * 1.2}))
        base = Path(folder) / "baseline.json"
        base.write_text(json.dumps({"benchmarks": {"sketch_drag_200": {"median_ms": baseline}}}))
        return subprocess.run([sys.executable, str(ROOT / "tools" / "benchmarks.py"), "compare", str(results),
                               "--baseline", str(base)], capture_output=True, text=True)


class Benchmarks(unittest.TestCase):
    def test_eleven_percent_slower_fails_and_says_which_and_how_much(self):
        run = compare(8.9)
        self.assertEqual(run.returncode, 1, run.stdout + run.stderr)
        self.assertIn("sketch_drag_200", run.stderr)
        self.assertIn("+11%", run.stderr)

    def test_within_ten_percent_passes(self):
        run = compare(8.7)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertIn("sketch_drag_200: median 8.700 ms", run.stdout)

    def test_a_benchmark_without_a_baseline_passes_and_says_so(self):
        with tempfile.TemporaryDirectory() as folder:
            (Path(folder) / "sketch_drag_200.json").write_text(json.dumps({"benchmark": "sketch_drag_200",
                                                                         "median_ms": 1.0}))
            base = Path(folder) / "none.json"
            base.write_text("{}")
            run = subprocess.run([sys.executable, str(ROOT / "tools" / "benchmarks.py"), "compare", folder,
                                  "--baseline", str(base)], capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertIn("no baseline", run.stdout)


if __name__ == "__main__":
    unittest.main()
