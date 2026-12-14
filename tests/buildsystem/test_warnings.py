"""A warning in our code stops the build, one in a library header does not (R-APP-904 TC-3)."""
import os
import subprocess
import unittest


class Warnings(unittest.TestCase):
    def build(self, target):
        done = subprocess.run([os.environ["CMAKE"], "--build", os.environ["BUILD_DIR"], "--config",
                               os.environ.get("CONFIG") or "Debug", "--target", target],
                              capture_output=True, text=True)
        return done.returncode, done.stdout + done.stderr

    def test_unused_variable_in_our_code_stops_the_build(self):
        code, output = self.build("probe_own_warning")
        self.assertNotEqual(code, 0, output)
        self.assertIn("-Wunused-variable", output)

    def test_unused_variable_in_a_library_header_does_not(self):
        code, output = self.build("probe_library_warning")
        self.assertEqual(code, 0, output)


if __name__ == "__main__":
    unittest.main()
