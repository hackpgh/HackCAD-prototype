"""Memory errors and undefined behaviour fail a test when HACKCAD_SANITIZE is on (R-APP-905 TC-1)."""
import tempfile
import unittest

import fixture


class Sanitizers(unittest.TestCase):
    def test_each_mistake_fails_its_test_and_is_named(self):
        with tempfile.TemporaryDirectory() as folder:
            fixture.build(self, "memory_errors", folder, "-DHACKCAD_SANITIZE=ON")
            code, output = fixture.run_tests(folder)
        self.assertNotEqual(code, 0, output)
        self.assertIn("2 tests failed out of 3", output)
        self.assertIn("heap-buffer-overflow", output)
        self.assertIn("signed integer overflow", output)


if __name__ == "__main__":
    unittest.main()
