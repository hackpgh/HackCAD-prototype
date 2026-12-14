"""The comment report names what has no Doxygen comment and never fails because of it (R-APP-905 TC-2)."""
import shutil
import subprocess
import sys
import unittest

import fixture

NO_DOXYGEN = 77  # ctest reports this code as "Skipped"


class CommentReport(unittest.TestCase):
    def test_missing_comments_are_listed_and_accepted(self):
        done = subprocess.run([sys.executable, str(fixture.ROOT / "tools" / "comment_report.py"),
                               "--root", str(fixture.FIXTURES / "reports")], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("3 of 5", done.stdout)
        self.assertIn("| function | `core::untested` | `src/untested.cpp:6` |", done.stdout)
        self.assertIn("| class | `core::Plain` | `src/untested.cpp:4` |", done.stdout)
        self.assertIn("| file | `untested.cpp` | `src/untested.cpp` |", done.stdout)
        self.assertNotIn("core::tested", done.stdout)


if __name__ == "__main__":
    if not shutil.which("doxygen"):
        print("doxygen is not installed")
        sys.exit(NO_DOXYGEN)
    unittest.main()
