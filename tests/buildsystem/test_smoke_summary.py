"""The line of a smoke build on the page of the run: test counts and the size of the module (R-APP-908 C5, TC-2)."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
JUNIT = '''<?xml version="1.0"?>
<testsuite name="Linux" tests="5" failures="1" errors="0" skipped="2">
<testcase name="files.good" status="run"/>
<testcase name="files.bad" status="fail"><failure message=""/></testcase>
<testcase name="session.killed" status="notrun"><skipped message="SKIP_REGULAR_EXPRESSION_MATCHED"/></testcase>
</testsuite>
'''


def summary(*arguments):
    return subprocess.run([sys.executable, str(ROOT / "tools" / "ci" / "smoke_summary.py"), *arguments],
                          capture_output=True, text=True, check=True).stdout


class SmokeSummary(unittest.TestCase):
    def test_counts_and_module_size(self):
        with tempfile.TemporaryDirectory() as folder:
            build = Path(folder) / "wasm"
            build.mkdir()
            (build / "junit.xml").write_text(JUNIT)
            (build / "core.wasm").write_bytes(b"\0" * 2_500_000)
            text = summary(str(build), "--module", str(build / "core.wasm"))
        self.assertIn("### wasm", text)
        self.assertIn("Tests labelled `core`: 5, of which 2 passed, 1 failed and 2 skipped", text)
        self.assertIn("- Failed: `files.bad`\n- Skipped: `session.killed`\n", text)
        self.assertNotIn("files.good", text)
        self.assertIn("`core.wasm`: 2.5 MB", text)

    def test_a_build_that_ran_nothing_says_so(self):
        with tempfile.TemporaryDirectory() as folder:
            text = summary(folder, "--module", str(Path(folder) / "core.wasm"))
        self.assertIn("Tests: none ran", text)
        self.assertIn("`core.wasm`: not built", text)


if __name__ == "__main__":
    unittest.main()
