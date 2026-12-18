"""Every header under include/ and src/ compiles alone, and a header that needs another first does not (#179)."""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = Path(os.environ["BUILD_DIR"])
SHELL = os.environ.get("SHELL_BUILT", "").upper() in ("1", "ON", "TRUE", "YES")
NEEDS_DAWN = {"renderer.h", "render_support.h", "renderer_inside.h", "shaders.h"}


def real(path):
    """A path with every link followed: a clone may sit behind one (/tmp is a link on a Mac), and CMake names headers by the path it was given (#227)."""
    return os.path.realpath(path)


def checked_headers(build):
    """The real paths of the headers that the generated checks under `build` include."""
    checked = set()
    for source in (Path(build) / "headers_alone").glob("headers_*/*.cpp"):
        first = source.read_text(encoding="utf-8").splitlines()[0]
        checked.add(real(first.split('"')[1]))
    return checked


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
        self.assertTrue(headers)
        self.assertEqual({str(p) for p in headers if real(p) not in checked_headers(BUILD)}, set())

    def test_a_clone_behind_a_link_is_compared_by_real_paths(self):
        with tempfile.TemporaryDirectory() as folder:
            top = Path(os.path.realpath(folder))
            (top / "clone" / "src").mkdir(parents=True)
            header = top / "clone" / "src" / "a.h"
            header.write_text("#pragma once\n", encoding="utf-8")
            (top / "link").symlink_to(top / "clone")
            check = top / "build" / "headers_alone" / "headers_x"
            check.mkdir(parents=True)
            (check / "a.cpp").write_text('#include "%s"\n#include "%s"\n' % ((top / "link" / "src" / "a.h",) * 2), encoding="utf-8")
            self.assertIn(real(header), checked_headers(top / "build"))
            self.assertEqual(real(top / "link" / "src" / "a.h"), real(header))

    def test_every_header_compiles_alone(self):
        code, output = self.build("headers_self_contained")
        self.assertEqual(code, 0, output)

    def test_header_that_needs_another_first_does_not(self):
        code, output = self.build("probe_header_alone")
        self.assertNotEqual(code, 0, output)
        self.assertIn("needs_string.h", output)


if __name__ == "__main__":
    unittest.main()
