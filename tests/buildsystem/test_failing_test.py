"""A failing GoogleTest case fails the ctest command and is named (R-APP-902 TC-3)."""
import tempfile
import unittest

import fixture


class FailingTest(unittest.TestCase):
    def run_fixture(self, folder, expected):
        fixture.build(self, "failing_test", folder, "-DEXPECTED=%d" % expected)
        return fixture.run_tests(folder)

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
