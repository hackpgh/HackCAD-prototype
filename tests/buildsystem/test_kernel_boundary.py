"""Open CASCADE stays inside the kernel adapter, as a shared library and without a drawing viewer (A-KERN-1 K1, K4)."""
import os
import re
import subprocess
import unittest
from pathlib import Path

from no_qt import loaded_libraries

ROOT = Path(__file__).resolve().parents[2]
ADAPTER = ROOT / "src" / "core" / "kernel"
# TKDESTEP, which reads STEP files, loads TKVCAF, TKV3d and TKService; nothing of HackCAD may use them, and nothing draws.
DRAWS = re.compile(r"TK(?:OpenGl\w*|MeshVS|D3DHost)\b")
VIEWER_MODULE = re.compile(r"\bTK(?:Service|V3d|OpenGl\w*|MeshVS|D3DHost|VCAF)\b")
VIEWER_HEADER = re.compile(r"#\s*include\s*<(?:V3d|AIS|Graphic3d|OpenGl|Aspect|Prs3d|PrsMgr|StdPrs|XCAFPrs|TPrsStd|MeshVS)\w*\.hxx>")


class KernelBoundary(unittest.TestCase):
    def test_core_code_cannot_include_the_kernel(self):
        done = subprocess.run([os.environ["CMAKE"], "--build", os.environ["BUILD_DIR"], "--config",
                               os.environ.get("CONFIG") or "Debug", "--target", "probe_core_kernel_header"],
                              capture_output=True, text=True)
        output = done.stdout + done.stderr
        self.assertNotEqual(done.returncode, 0, "TopoDS_Shape.hxx could be included from the core")
        self.assertRegex(output, r"TopoDS_Shape\.hxx.*(?:not found|No such file)")

    def test_only_the_adapter_names_the_kernel(self):
        users = {p for folder in ("src", "include") for p in (ROOT / folder).rglob("*.*")
                 if re.search(r"#\s*include\s*<\w+\.hxx>", p.read_text(encoding="utf-8"))}
        self.assertTrue(users)
        self.assertEqual({p for p in users if ADAPTER not in p.parents}, set())
        self.assertNotIn(ADAPTER / "kernel.h", users)

    def test_private_header_is_used_in_the_adapter_only(self):
        for path in (ROOT / "src").rglob("*.*"):
            if ADAPTER not in path.parents:
                self.assertNotIn("kernel/inside.h", path.read_text(encoding="utf-8"), str(path))

    def test_shared_and_without_viewer(self):
        libraries = "\n".join(loaded_libraries(os.environ["CORE_TESTS"]))
        self.assertIn("TKMesh", libraries)
        self.assertNotRegex(libraries, DRAWS)

    def test_nothing_uses_the_viewer(self):
        for path in ADAPTER.rglob("*.*"):
            self.assertNotRegex(path.read_text(encoding="utf-8"), VIEWER_HEADER, str(path))
        build = re.sub(r"#.*", "", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"))
        self.assertNotRegex(build, VIEWER_MODULE)


if __name__ == "__main__":
    unittest.main()
