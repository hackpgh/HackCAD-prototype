"""A failing GoogleTest case fails the ctest command and is named (R-APP-902 TC-3)."""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

FIXTURE = Path(__file__).resolve().parent / "fixtures" / "failing_test"
ROOT = Path(__file__).resolve().parents[2]


class FailingTest(unittest.TestCase):
    def run_fixture(self, folder, expected):
        config = os.environ.get("CONFIG") or "Debug"
        for command in (
            [os.environ["CMAKE"], "-G", os.environ["GENERATOR"], "-S", str(FIXTURE), "-B", folder, "-DCMAKE_BUILD_TYPE=" + config,
             "-DHACKCAD_SOURCE_DIR=" + str(ROOT), "-DGTest_DIR=" + os.environ["GTEST_DIR"],
             "-DCMAKE_CXX_COMPILER=" + os.environ["CXX_COMPILER"], "-DEXPECTED=%d" % expected],
            [os.environ["CMAKE"], "--build", folder, "--config", config],
        ):
            done = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        done = subprocess.run([os.environ["CTEST"], "--test-dir", folder, "-C", config], capture_output=True, text=True)
        return done.returncode, done.stdout + done.stderr

    def test_failure_is_reported_and_its_correction_passes(self):
        # A folder each: the old make on macOS misses a change made within the same second.
        with tempfile.TemporaryDirectory() as folder:
            code, output = self.run_fixture(folder, 3)
            self.assertNotEqual(code, 0, output)
            self.assertIn("1 tests failed out of 2", output)
            self.assertRegex(output, r"sample\.depends_on_expected.*Failed")
        with tempfile.TemporaryDirectory() as folder:
            code, output = self.run_fixture(folder, 2)
            self.assertEqual(code, 0, output)


if __name__ == "__main__":
    unittest.main()
