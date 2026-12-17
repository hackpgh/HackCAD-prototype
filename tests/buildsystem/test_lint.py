"""clang-tidy finds in src/ what the compiler does not see: a read and a move of one object in one call, and a name of
the standard library whose header is not included (#185). The checks are in .clang-tidy, beside their reasons.

Skipped with the reason where clang-tidy is missing or too old, never passed; with HACKCAD_REQUIRE_LINT=1 (GitHub's
Linux job, which installs it) that is a failure instead.
"""
import json
import os
import re
import subprocess
import sys
import time
import unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PROBES = Path(__file__).resolve().parent / "probes"
BUILD = Path(os.environ.get("BUILD_DIR", "."))
CLANG_TIDY = os.environ.get("CLANG_TIDY", "")
OLDEST = 18  # the first with the options of misc-include-cleaner that .clang-tidy sets
SKIPPED = 77
FINDING = re.compile(r"^(.+?):(\d+):(\d+): (?:error|warning): (.*)$", re.M)


def version():
    try:
        done = subprocess.run([CLANG_TIDY, "--version"], capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.SubprocessError):
        return None
    found = re.search(r"version (\d+)", done.stdout)
    return int(found.group(1)) if found else None


def why_not():
    """Why the lint cannot run here, or None."""
    if not CLANG_TIDY or CLANG_TIDY.endswith("-NOTFOUND"):
        return "clang-tidy was not found when CMake configured this folder (see cmake/HackCADChecks.cmake)"
    major = version()
    if major is None:
        return f"{CLANG_TIDY} does not run"
    if major < OLDEST:
        return f"clang-tidy {major} is older than {OLDEST}"
    if not (BUILD / "compile_commands.json").is_file():
        return f"{BUILD} has no compile_commands.json: this generator does not write one"
    return None


def header_filter():
    """Our own headers, whichever separator the system writes."""
    separator = r"[/\\]"
    folder = separator.join(re.escape(part) for part in ROOT.parts[1:])
    return f".*{folder}{separator}(src|include){separator}"


def tidy(source):
    done = subprocess.run([CLANG_TIDY, "--quiet", "-p", str(BUILD), f"--config-file={ROOT / '.clang-tidy'}",
                           f"--header-filter={header_filter()}", str(source)], capture_output=True, text=True)
    return done.returncode, done.stdout + done.stderr


def compiled():
    """Each file of the compile database once."""
    entries = json.loads((BUILD / "compile_commands.json").read_text(encoding="utf-8"))
    return sorted({Path(e["directory"], e["file"]).resolve() for e in entries})


class Lint(unittest.TestCase):
    def test_our_code_passes(self):
        sources = [p for p in compiled() if (ROOT / "src") in p.parents]
        self.assertGreater(len(sources), 0, "the compile database has no file of src/")
        started = time.monotonic()
        with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
            results = list(pool.map(tidy, sources))
        print(f"clang-tidy {version()}: {len(sources)} files of src/ in {time.monotonic() - started:.1f} s",
              file=sys.stderr)
        findings = sorted({f"{m.group(1)}:{m.group(2)}: {m.group(4)}" for _, out in results for m in FINDING.finditer(out)})
        self.assertEqual(findings, [], "\n".join(findings))
        failed = [out for code, out in results if code != 0]
        self.assertEqual(failed, [], "\n".join(failed))

    def test_probes_are_in_the_compile_database(self):
        files = compiled()
        for name in ("read_and_move.cpp", "unlisted_include.cpp"):
            self.assertIn((PROBES / name).resolve(), files)

    def test_read_and_move_in_one_call_is_refused(self):
        code, output = tidy(PROBES / "read_and_move.cpp")
        self.assertNotEqual(code, 0, output)
        self.assertIn("[bugprone-use-after-move", output)
        self.assertIn("unsequenced", output)

    def test_standard_name_without_its_header_is_refused(self):
        code, output = tidy(PROBES / "unlisted_include.cpp")
        self.assertNotEqual(code, 0, output)
        self.assertIn('no header providing "std::size_t" is directly included', output)
        self.assertIn("[misc-include-cleaner", output)


if __name__ == "__main__":
    reason = why_not()
    if reason:
        required = os.environ.get("HACKCAD_REQUIRE_LINT") == "1"
        print(("FAIL" if required else "SKIP") + f": the lint did not run: {reason}", file=sys.stderr)
        sys.exit(1 if required else SKIPPED)
    unittest.main()
