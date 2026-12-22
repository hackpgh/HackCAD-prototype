"""The release package of this build (R-APP-910 TC-2: C3, C4, C5, C6, C8), made and checked as the release workflow
does it: tools/package.py makes the archive into a temporary folder, then unpacks it into another and starts the app from
there with --version, which must print the version this build was configured with. On macOS codesign checks the
signature and dyld says which libraries were loaded; none may come from the build folder, vcpkg or a Qt installation.

Skipped (77) where the package of this build cannot be made on this computer.
"""
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PACKAGE = ROOT / "tools" / "package.py"
BUILD = Path(os.environ["BUILD_DIR"])
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True

from pack import check, common  # noqa: E402


def package(*arguments):
    return subprocess.run([sys.executable, str(PACKAGE)] + [str(a) for a in arguments], capture_output=True, text=True,
                          check=False)


class Package(unittest.TestCase):
    def test_the_package_of_this_build_is_complete_and_starts_elsewhere(self):
        inputs = common.load_inputs(BUILD)
        version = inputs["version"]
        with tempfile.TemporaryDirectory(prefix="hackcad-release-") as temporary:
            made = package("make", BUILD, "--out", temporary)
            self.assertEqual(made.returncode, 0, made.stdout + made.stderr)
            archive = Path(made.stdout.strip())
            self.assertEqual(archive.name, common.archive_name(version, inputs["label"]))
            checked = package("check", archive, "--version", version)
            self.assertEqual(checked.returncode, 0, checked.stdout + checked.stderr)
            self.assertIn("started: True", checked.stdout)
            print(checked.stdout)


def main():
    try:
        inputs = common.load_inputs(BUILD)
    except (common.PackageError, KeyError, json.JSONDecodeError) as error:
        print("SKIP: %s" % error)
        return 77
    if inputs["label"] != check.host_label():
        print("SKIP: the %s package is made on that system" % inputs["label"])
        return 77
    if inputs["label"] == "windows-x64" and not os.environ.get("VCToolsRedistDir"):
        print("SKIP: the Windows package needs Visual Studio's environment for its C++ runtime")
        return 77
    result = unittest.main(exit=False).result
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
