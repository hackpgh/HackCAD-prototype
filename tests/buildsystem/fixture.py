"""Builds one of the small projects in fixtures/ with this build's compiler and GoogleTest, and runs its tests."""
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FIXTURES = Path(__file__).resolve().parent / "fixtures"


def environment(config):
    """On Windows a program finds GoogleTest's DLL through PATH only."""
    env = dict(os.environ)
    if sys.platform == "win32":
        installed = Path(env["GTEST_DIR"]).parents[1]
        folder = installed / "debug" / "bin" if config == "Debug" else installed / "bin"
        env["PATH"] = str(folder) + os.pathsep + env["PATH"]
    return env


def build(test, name, folder, *options):
    """Configures and builds the fixture in the folder; the test case fails when that does not work."""
    config = os.environ.get("CONFIG") or "Debug"
    for command in (
        [os.environ["CMAKE"], "-G", os.environ["GENERATOR"], "-S", str(FIXTURES / name), "-B", folder,
         "-DCMAKE_BUILD_TYPE=" + config, "-DHACKCAD_SOURCE_DIR=" + str(ROOT), "-DGTest_DIR=" + os.environ["GTEST_DIR"],
         "-DCMAKE_CXX_COMPILER=" + os.environ["CXX_COMPILER"], "-DCMAKE_MAKE_PROGRAM=" + os.environ["MAKE_PROGRAM"], *options],
        [os.environ["CMAKE"], "--build", folder, "--config", config],
    ):
        done = subprocess.run(command, env=environment(config), capture_output=True, text=True)
        test.assertEqual(done.returncode, 0, done.stdout + done.stderr)


def run_tests(folder):
    """The exit code of ctest and what it printed."""
    config = os.environ.get("CONFIG") or "Debug"
    done = subprocess.run([os.environ["CTEST"], "--test-dir", folder, "-C", config, "--output-on-failure"],
                          env=environment(config), capture_output=True, text=True)
    return done.returncode, done.stdout + done.stderr
