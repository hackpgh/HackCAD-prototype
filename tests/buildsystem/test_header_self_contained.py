"""Every header under include/ and src/ compiles alone, and a header that needs another first does not (#179)."""
import os
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = Path(os.environ["BUILD_DIR"])
SHELL = os.environ.get("SHELL_BUILT", "").upper() in ("1", "ON", "TRUE", "YES")
NEEDS_DAWN = {"renderer.h", "render_support.h", "renderer_inside.h", "shaders.h"}


class HeaderSelfContained(unittest.TestCase):
    def build(self, target):
        done = subprocess.run([os.environ["CMAKE"], "--build", str(BUILD), "--config",
                               os.environ.get("CONFIG") or "Debug", "--target", target],
                              capture_output=True, text=True)
        return done.returncode, done.stdout + done.stderr

    def test_every_header_is_checked(self):
        headers = {p for folder in ("include", "src") for p in (ROOT / folder).rglob("*.h")}
        if not SHELL:
            headers = {p for p in headers if "shell" not in p.parts and not (p.parent.name == "render" and p.name in NEEDS_DAWN)}
        checked = set()
        for source in (BUILD / "headers_alone").glob("headers_*/*.cpp"):
            first = source.read_text(encoding="utf-8").splitlines()[0]
            checked.add(Path(first.split('"')[1]))
        self.assertTrue(headers)
        self.assertEqual({str(p) for p in headers - checked}, set())

    def test_every_header_compiles_alone(self):
        code, output = self.build("headers_self_contained")
        self.assertEqual(code, 0, output)

    def test_header_that_needs_another_first_does_not(self):
        code, output = self.build("probe_header_alone")
        self.assertNotEqual(code, 0, output)
        self.assertIn("needs_string.h", output)


if __name__ == "__main__":
    unittest.main()
