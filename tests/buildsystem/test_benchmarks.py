"""The comparison of the benchmarks of two versions (R-APP-909 TC-1, C3-C5; R-SKT-004 TC-2)."""
import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools" / "benchmarks.py"

spec = importlib.util.spec_from_file_location("benchmarks", TOOL)
benchmarks = importlib.util.module_from_spec(spec)
spec.loader.exec_module(benchmarks)


def write(folder, cases):
    """Result files as a benchmark program writes them: name -> median, or (median, budget)."""
    folder.mkdir(parents=True, exist_ok=True)
    for name, value in cases.items():
        median, budget = value if isinstance(value, tuple) else (value, None)
        report = {"benchmark": name, "median_ms": median, "p95_ms": median * 1.1}
        if budget is not None:
            report["budget_ms"] = budget
        (folder / (name + ".json")).write_text(json.dumps(report))


def compare(before, after):
    """`benchmarks.py compare` on two sets of results."""
    with tempfile.TemporaryDirectory() as folder:
        write(Path(folder) / "old", before)
        write(Path(folder) / "new", after)
        return subprocess.run([sys.executable, str(TOOL), "compare", str(Path(folder) / "old"), str(Path(folder) / "new")],
                              capture_output=True, text=True)


class Compare(unittest.TestCase):
    # R-APP-909 TC-1
    def test_both_limits_apply_and_a_new_case_is_listed(self):
        for median, ok, says in ((10.9, True, "+9%"), (11.2, False, "+12%"), (17.0, False, "over its budget")):
            run = compare({"sketch_drag_200": 10.0}, {"sketch_drag_200": (median, 16.0), "rebuild_new": (50.0, 100.0)})
            self.assertEqual(run.returncode, 0 if ok else 1, run.stdout + run.stderr)
            self.assertIn(says, run.stdout + run.stderr)
            self.assertRegex(run.stdout, r"\| `rebuild_new` \| new \| 50\.0 ms \| — \| 100 ms \| new \|")
        run = compare({"sketch_drag_200": 10.0}, {"sketch_drag_200": (11.2, 16.0)})
        self.assertIn("error: sketch_drag_200 is +12% slower than before (10.000 ms, now 11.200 ms; at most +10%)", run.stderr)

    # R-SKT-004 TC-2
    def test_eleven_percent_slower_fails_and_says_which_and_how_much(self):
        run = compare({"sketch_drag_200": 8.0}, {"sketch_drag_200": 8.9})
        self.assertEqual(run.returncode, 1, run.stdout + run.stderr)
        self.assertIn("sketch_drag_200", run.stderr)
        self.assertIn("+11%", run.stderr)
        run = compare({"sketch_drag_200": 8.0}, {"sketch_drag_200": 8.7})
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_the_table_has_both_medians_the_change_and_the_budget(self):  # R-APP-909 C5
        run = compare({"preview_extrude_200": 40.0}, {"preview_extrude_200": (42.0, 200.0)})
        self.assertIn("| Case | Before | Now | Change | Budget | Verdict |", run.stdout)
        self.assertIn("| `preview_extrude_200` | 40.0 ms | 42.0 ms | +5% | 200 ms | ok |", run.stdout)

    def test_a_case_the_new_version_lost_is_named(self):
        run = compare({"gone": 1.0, "kept": 1.0}, {"kept": 1.0})
        self.assertEqual(run.returncode, 1, run.stdout + run.stderr)
        self.assertIn("gone", run.stderr)

    def test_no_results_is_an_error(self):
        run = compare({}, {})
        self.assertEqual(run.returncode, 1)
        self.assertIn("no benchmark results", run.stderr)


class TwoRuns(unittest.TestCase):
    """A slowdown counts only when the second run of both versions shows it too (R-APP-909 C3)."""

    def measure(self, medians):
        """`medians`: per run, (old, new) of `sketch_drag_200`. Returns the rows, whether all is well, and the runs made."""
        made = []

        def runner(build, program):
            old, new = medians[len(made) // 2]
            made.append((build.name, program))
            write(build / "benchmarks", {"sketch_drag_200": (old if build.name == "old" else new, 16.0)})
            return 0

        with tempfile.TemporaryDirectory() as folder:
            old, new = Path(folder) / "old", Path(folder) / "new"
            for one in (old, new):
                (one / "tests").mkdir(parents=True)
                (one / "tests" / ("sketch_benchmark" + benchmarks.EXE)).write_text("")
            rows, ok = benchmarks.measure(old, new, ["sketch_benchmark"], runner)
        return rows, ok, made

    def test_slower_once_passes(self):
        rows, ok, made = self.measure([(1.0, 1.3), (1.0, 1.05)])
        self.assertTrue(ok)
        self.assertEqual(len(made), 4)  # both versions, twice
        self.assertEqual(rows[0]["verdict"], "ok, slower only in the first run (+30%)")

    def test_slower_twice_fails_with_both_changes(self):
        rows, ok, made = self.measure([(1.0, 1.3), (1.0, 1.2)])
        self.assertFalse(ok)
        self.assertEqual(rows[0]["verdict"], "slower in both runs (+30%, +20%)")

    def test_within_the_limit_runs_once(self):
        rows, ok, made = self.measure([(1.0, 1.05)])
        self.assertTrue(ok)
        self.assertEqual(made, [("old", "sketch_benchmark"), ("new", "sketch_benchmark")])

    def test_over_budget_twice_fails(self):
        rows, ok, _ = self.measure([(20.0, 20.0), (20.0, 20.0)])
        self.assertFalse(ok)
        self.assertEqual(rows[0]["verdict"], "over its budget in both runs")

    def test_a_program_the_old_version_lacks_makes_its_cases_new(self):  # R-APP-909 C4
        def runner(build, program):
            write(build / "benchmarks", {"preview_extrude_200": (30.0, 100.0)})
            return 0

        with tempfile.TemporaryDirectory() as folder:
            old, new = Path(folder) / "old", Path(folder) / "new"
            (old / "tests").mkdir(parents=True)
            (new / "tests").mkdir(parents=True)
            (new / "tests" / ("preview_benchmark" + benchmarks.EXE)).write_text("")
            ran = []
            rows, ok = benchmarks.measure(old, new, ["preview_benchmark"],
                                          lambda build, program: ran.append(build.name) or runner(build, program))
        self.assertTrue(ok)
        self.assertEqual(ran, ["new"])
        self.assertEqual(rows[0]["verdict"], "new")


class Targets(unittest.TestCase):
    def test_only_the_programs_a_build_knows_are_built(self):
        listing = "all: phony\nsketch_benchmark: phony\ntests/sketch_benchmark: CXX_EXECUTABLE_LINKER__sketch_benchmark\n"
        self.assertEqual(benchmarks.known(listing, benchmarks.PROGRAMS), ["sketch_benchmark"])


if __name__ == "__main__":
    unittest.main()
