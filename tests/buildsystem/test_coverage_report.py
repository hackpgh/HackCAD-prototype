"""The coverage report counts untested code and never fails because of it (R-APP-905 TC-2)."""
import subprocess
import sys
import tempfile
import unittest

import fixture


class CoverageReport(unittest.TestCase):
    def test_low_coverage_is_reported_and_accepted(self):
        with tempfile.TemporaryDirectory() as folder:
            fixture.build(self, "reports", folder, "-DHACKCAD_COVERAGE=ON")
            done = subprocess.run([sys.executable, str(fixture.ROOT / "tools" / "coverage_report.py"), folder,
                                   "--root", str(fixture.FIXTURES / "reports")], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        # tested() has 3 lines and untested() 8, though nothing links untested.cpp into the test program.
        self.assertIn("**27.3%** of lines (3 of 11), target 85%", done.stdout)
        self.assertIn("| `src/tested.cpp` | 100.0% | 3 of 3 |", done.stdout)
        self.assertIn("| `src/untested.cpp` | 0.0% | 0 of 8 |", done.stdout)


if __name__ == "__main__":
    unittest.main()
