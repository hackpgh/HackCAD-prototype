"""The shell can include the public header and nothing behind it (R-APP-901 TC-3)."""
import os
import re
import subprocess
import unittest
from pathlib import Path

SHELL = Path(__file__).resolve().parents[2] / "src" / "shell"
NOT_FOUND = ("file not found", "No such file or directory", "Cannot open include file")


class ShellIsolation(unittest.TestCase):
    def build(self, target):
        done = subprocess.run([os.environ["CMAKE"], "--build", os.environ["BUILD_DIR"], "--config",
                               os.environ.get("CONFIG") or "Debug", "--target", target],
                              capture_output=True, text=True)
        return done.returncode, done.stdout + done.stderr

    def assert_header_not_found(self, target, header):
        code, output = self.build(target)
        self.assertNotEqual(code, 0, "%s could be included from shell code" % header)
        self.assertTrue(any(header in line and any(n in line for n in NOT_FOUND) for line in output.splitlines()), output)

    def test_private_core_header_is_out_of_reach(self):
        self.assert_header_not_found("probe_private_header", "core/title.h")

    def test_kernel_header_is_out_of_reach(self):
        self.assert_header_not_found("probe_kernel_header", "TopoDS_Shape.hxx")

    def test_public_header_compiles(self):
        code, output = self.build("probe_public_header")
        self.assertEqual(code, 0, output)

    def test_shell_takes_no_way_around_by_relative_path(self):
        for path in SHELL.rglob("*.*"):
            self.assertNotRegex(path.read_text(), re.compile(r"#\s*include.*\.\./"), str(path))


if __name__ == "__main__":
    unittest.main()
