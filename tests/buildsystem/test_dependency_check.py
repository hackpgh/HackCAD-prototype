"""The dependency check refuses what it must (R-APP-903 TC-2, TC-3)."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CHECK = ROOT / "tools" / "check_dependencies.py"

ENTRY = """## {name}

- **Purpose:** test
- **Stability:** test
- **Own dependencies:** none
- **Share used:** all of it
- **Licence:** {licence}
- **Version:** 1.0
"""


class DependencyCheck(unittest.TestCase):
    def run_check(self, libraries, entries, triplet="arm64-osx-dynamic", extra=(), workflow=""):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "docs").mkdir()
            (root / ".github" / "workflows").mkdir(parents=True)
            (root / ".github" / "workflows" / "ci.yml").write_text(workflow)
            (root / "vcpkg.json").write_text(json.dumps({
                "dependencies": libraries[:1],
                "features": {"more": {"description": "x", "dependencies": [{"name": n} for n in libraries[1:]]}},
            }))
            (root / "CMakePresets.json").write_text(json.dumps({"version": 3, "configurePresets": [
                {"name": "base", "hidden": True, "cacheVariables": {"VCPKG_TARGET_TRIPLET": triplet}},
                {"name": "desktop", "inherits": "base"},
            ]}))
            (root / "docs" / "dependencies.md").write_text(
                "# Libraries\n\n" + "\n".join(ENTRY.format(name=n, licence=l) for n, l in entries.items()))
            done = subprocess.run([sys.executable, str(CHECK), "--root", folder, *extra],
                                  capture_output=True, text=True)
            return done.returncode, done.stdout + done.stderr

    def assert_refused(self, result, *words):
        code, output = result
        self.assertNotEqual(code, 0, output)
        line = next((l for l in output.splitlines() if l.startswith("FAIL") and words[0] in l), "")
        for word in words:
            self.assertIn(word, line, output)

    def test_complete_record_passes(self):
        code, output = self.run_check(["eigen3", "gtest"], {"eigen3": "`MPL-2.0`", "gtest": "`BSD-3-Clause`"})
        self.assertEqual(code, 0, output)

    def test_unrecorded_library_is_named(self):
        self.assert_refused(self.run_check(["eigen3", "fmt"], {"eigen3": "`MPL-2.0`"}), "fmt", "no entry")

    def test_empty_field_is_named(self):
        self.assert_refused(self.run_check(["eigen3"], {"eigen3": ""}), "eigen3", "licence")

    def test_gpl_is_refused(self):
        self.assert_refused(self.run_check(["tool"], {"tool": "`GPL-3.0`"}), "tool", "GPL-3.0", "never")
        self.assert_refused(self.run_check(["tool"], {"tool": "`AGPL-3.0-only`"}), "tool", "AGPL-3.0-only", "never")

    def test_unknown_licence_is_refused(self):
        self.assert_refused(self.run_check(["tool"], {"tool": "`Proprietary`"}), "tool", "not on the allowed list")

    def test_static_lgpl_is_refused(self):
        entry = {"opencascade": "`LGPL-2.1-only`"}
        for triplet in ("arm64-osx", "x64-linux", "x64-windows-static", "x64-windows-static-md"):
            self.assert_refused(self.run_check(["opencascade"], entry, triplet), "opencascade", "must be shared", triplet)
        for triplet in ("arm64-osx-dynamic", "x64-linux-dynamic", "x64-windows"):
            code, output = self.run_check(["opencascade"], entry, triplet)
            self.assertEqual(code, 0, output)

    def test_action_needs_an_entry_and_a_commit_hash(self):
        entry = {"eigen3": "`MPL-2.0`", "some/action": "`MIT`"}
        pinned = "      - uses: some/action@%s # v1\n      - uses: ./.github/actions/ours\n" % ("0a" * 20)
        code, output = self.run_check(["eigen3"], entry, workflow=pinned)
        self.assertEqual(code, 0, output)
        self.assert_refused(self.run_check(["eigen3"], {"eigen3": "`MPL-2.0`"}, workflow=pinned), "some/action", "no entry")
        self.assert_refused(self.run_check(["eigen3"], entry, workflow="      - uses: some/action@v1\n"),
                            "some/action", "not a commit hash")

    def test_static_lgpl_in_this_build_is_refused(self):
        self.assert_refused(self.run_check(["opencascade"], {"opencascade": "`LGPL-2.1-only`"},
                                           extra=["--built", "opencascade=STATIC_LIBRARY"]),
                            "opencascade", "must be shared", "this build")


if __name__ == "__main__":
    unittest.main()
