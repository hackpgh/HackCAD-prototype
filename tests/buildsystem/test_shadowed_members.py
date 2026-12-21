"""A parameter or a variable that hides a member of its class stops no compiler on the Mac, but MSVC refuses it
under /W4 (C4458) and with /WX the Windows build stops (#308). Clang says it under -Wshadow, which also says more than
we want (a copy in a lambda capture, a name used again in a nested scope), so only its "shadows a field" is taken, and
only for src/: the lambdas of src/render name their parameters like fields of the renderer, which MSVC passes.

The two probes show that the scan finds the old line and leaves the repaired one alone.
"""
import json
import os
import re
import shlex
import subprocess
import unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PROBES = Path(__file__).resolve().parent / "probes"
BUILD = Path(os.environ.get("BUILD_DIR", "."))
FIELD = re.compile(r"^(.+?):(\d+):\d+: (?:warning|error): declaration shadows a field of (.+?) \[", re.M)
SKIPPED_FOLDERS = ("src/render",)  # lambda parameters named like fields of Renderer::Inside, which MSVC passes


def entries():
    return json.loads((BUILD / "compile_commands.json").read_text(encoding="utf-8"))


def say(entry, source):
    """What clang says under -Wshadow about `source`, compiled as the database compiles the file of `entry`."""
    own = Path(entry["directory"], entry["file"]).resolve()
    words = shlex.split(entry["command"])
    for flag in ("-o", "-MF", "-MT", "-MQ"):
        while flag in words:
            at = words.index(flag)
            del words[at:at + 2]
    words = [w for w in words if w not in ("-MD", "-MMD", "-c")]
    words = [str(source) if Path(entry["directory"], w).resolve() == own else w for w in words]
    done = subprocess.run(words + ["-fsyntax-only", "-Wshadow", "-Wno-error"], cwd=entry["directory"],
                          capture_output=True, text=True)
    return done.stderr


def of_ours(entry):
    path = Path(entry["directory"], entry["file"]).resolve()
    relative = path.relative_to(ROOT).as_posix() if ROOT in path.parents else ""
    return relative.startswith("src/") and not relative.startswith(SKIPPED_FOLDERS)


def scan(entry):
    out = say(entry, Path(entry["directory"], entry["file"]))
    return [f"{m.group(1)}:{m.group(2)}: {m.group(3)}" for m in FIELD.finditer(out)]


class ShadowedMembers(unittest.TestCase):
    def probe(self, name):
        """The command of the first file of src/ with the probe in its place."""
        return say(next(e for e in entries() if of_ours(e)), PROBES / name)

    def test_the_old_line_is_found(self):
        self.assertRegex(self.probe("shadowed_member.cpp"), FIELD)

    def test_the_repaired_line_is_left_alone(self):
        self.assertNotRegex(self.probe("unshadowed_member.cpp"), FIELD)

    def test_no_member_of_ours_is_hidden(self):
        sources = [e for e in entries() if of_ours(e)]
        self.assertGreater(len(sources), 0, "the compile database has no file of src/")
        with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
            found = sorted({line for lines in pool.map(scan, sources) for line in lines})
        self.assertEqual(found, [], "\n".join(found))


if __name__ == "__main__":
    unittest.main()
