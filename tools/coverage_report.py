#!/usr/bin/env python3
"""Runs the tests labelled `core` and reports how many lines of hackcad_core they reach (R-APP-905).

The build folder must be configured with HACKCAD_COVERAGE=ON and built. The report is Markdown on standard
output. The percentage never changes the exit code; only tests that fail, or tools that are missing, do.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

TARGET = 85


def cached(build, name):
    """A value from the build folder's CMakeCache.txt."""
    match = re.search(r"^%s:\w+=(.*)$" % name, (build / "CMakeCache.txt").read_text(encoding="utf-8"), re.M)
    return match.group(1) if match else ""


def llvm_tool(compiler, name):
    """The tool that belongs to the compiler: another version may not read its files."""
    found = subprocess.run([compiler, "-print-prog-name=" + name], capture_output=True, text=True).stdout.strip()
    if shutil.which(found):
        return found
    if sys.platform == "darwin":
        return subprocess.run(["xcrun", "-f", name], check=True, capture_output=True, text=True).stdout.strip()
    sys.exit("%s of %s was not found; install the LLVM tools of the same version" % (name, compiler))


def measure(build):
    """What llvm-cov says about the library after a run of the core tests."""
    compiler = cached(build, "CMAKE_CXX_COMPILER")
    with tempfile.TemporaryDirectory() as folder:
        env = dict(os.environ, LLVM_PROFILE_FILE=str(Path(folder) / "%p.profraw"))
        tests = subprocess.run([cached(build, "CMAKE_CTEST_COMMAND") or "ctest", "--test-dir", str(build), "-L", "core",
                                "--output-on-failure", "--no-tests=error"], env=env, capture_output=True, text=True)
        if tests.returncode:
            sys.exit(tests.stdout + tests.stderr)
        merged = Path(folder) / "core.profdata"
        subprocess.run([llvm_tool(compiler, "llvm-profdata"), "merge", "-sparse", "-o", str(merged),
                        *map(str, Path(folder).glob("*.profraw"))], check=True)
        # The library, not the test program: the linker drops code that no test uses from the program.
        export = subprocess.run([llvm_tool(compiler, "llvm-cov"), "export", "-summary-only",
                                 "-instr-profile", str(merged), str(build / "libhackcad_core.a")],
                                check=True, capture_output=True, text=True).stdout
    return json.loads(export)["data"][0]["files"]


def report(files, root):
    rows, covered, count = [], 0, 0
    for item in sorted(files, key=lambda f: f["filename"]):
        path = Path(item["filename"])
        if root not in path.parents:
            continue  # code from a library's header
        lines = item["summary"]["lines"]
        covered += lines["covered"]
        count += lines["count"]
        rows.append("| `%s` | %.1f%% | %d of %d |" % (path.relative_to(root).as_posix(), lines["percent"],
                                                     lines["covered"], lines["count"]))
    if not count:
        sys.exit("No line of %s was measured; was the folder built with HACKCAD_COVERAGE=ON?" % root)
    return "\n".join(["## Test coverage of hackcad_core", "",
                      "**%.1f%%** of lines (%d of %d), target %d%%" % (100 * covered / count, covered, count, TARGET),
                      "", "| File | Lines reached | |", "|---|---|---|", *rows, ""])


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("build", type=Path, help="build folder configured with HACKCAD_COVERAGE=ON")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1], help="the source folder")
    options = parser.parse_args()
    print(report(measure(options.build.resolve()), options.root.resolve()))


if __name__ == "__main__":
    main()
