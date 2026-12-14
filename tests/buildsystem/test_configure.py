"""Where the libraries come from, and what is said when one is missing (R-APP-901 TC-4).

A stand-in for vcpkg prints what it was asked for and stops, so nothing is downloaded or built.
"""
import os
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CMAKE = os.environ["CMAKE"]
PRESET = os.environ["HOST_PRESET"]
TRIPLET = os.environ["HOST_TRIPLET"]
STAND_IN = 'message(FATAL_ERROR "ASKED triplet=${VCPKG_TARGET_TRIPLET} features=[${VCPKG_MANIFEST_FEATURES}]")\n'


class Configure(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        toolchain = self.folder / "vcpkg" / "scripts" / "buildsystems" / "vcpkg.cmake"
        toolchain.parent.mkdir(parents=True)
        toolchain.write_text(STAND_IN)

    def configure(self, *arguments, **variables):
        env = {k: v for k, v in os.environ.items()
               if k not in ("VCPKG_ROOT", "CMAKE_PREFIX_PATH", "CMAKE_TOOLCHAIN_FILE")}
        env.update(variables)
        done = subprocess.run([CMAKE, *arguments, "-B", str(self.folder / "build")],
                              cwd=ROOT, env=env, capture_output=True, text=True)
        self.assertNotEqual(done.returncode, 0, "configuring should have stopped")
        return re.sub(r"\s+", " ", done.stdout + done.stderr)

    def vcpkg(self):
        return str(self.folder / "vcpkg")

    def test_plain_command_uses_vcpkg_when_vcpkg_root_is_set(self):
        output = self.configure("-S", ".", VCPKG_ROOT=self.vcpkg())
        self.assertIn("ASKED triplet=%s features=[tests;renderer;shell]" % TRIPLET, output)

    @unittest.skipUnless(PRESET, "no preset for this computer")
    def test_preset_uses_vcpkg_with_its_triplet(self):
        self.assertIn("ASKED triplet=%s " % TRIPLET, self.configure("--preset", PRESET, VCPKG_ROOT=self.vcpkg()))

    @unittest.skipUnless(PRESET, "no preset for this computer")
    def test_preset_without_vcpkg_says_what_to_set(self):
        self.assertIn("VCPKG_ROOT", self.configure("--preset", PRESET))

    def test_installed_qt_is_used_instead_of_building_one(self):
        config = self.folder / "qt" / "lib" / "cmake" / "Qt6" / "Qt6Config.cmake"
        config.parent.mkdir(parents=True)
        config.write_text("")
        qt = str(self.folder / "qt")
        self.assertIn("features=[tests;renderer]",
                      self.configure("-S", ".", VCPKG_ROOT=self.vcpkg(), CMAKE_PREFIX_PATH=qt))
        self.assertIn("features=[tests;renderer;shell]",
                      self.configure("-S", ".", "-DHACKCAD_QT=vcpkg", "--fresh",
                                     VCPKG_ROOT=self.vcpkg(), CMAKE_PREFIX_PATH=qt))

    def test_core_alone_asks_for_no_qt_and_no_dawn(self):
        self.assertIn("features=[tests]",
                      self.configure("-S", ".", "-DHACKCAD_BUILD_SHELL=OFF", VCPKG_ROOT=self.vcpkg()))

    def test_a_folder_keeps_its_choice(self):
        self.configure("-S", ".", VCPKG_ROOT=self.vcpkg())
        self.assertIn("ASKED triplet=%s features=[tests;renderer;shell]" % TRIPLET, self.configure("-S", "."))

    def test_too_old_library_is_named_with_its_version(self):
        config = self.folder / "old" / "lib" / "cmake" / "OpenCASCADE" / "OpenCASCADEConfig.cmake"
        config.parent.mkdir(parents=True)
        config.write_text("set(OpenCASCADE_VERSION 7.9.3)\n")
        output = self.configure("-S", ".", CMAKE_PREFIX_PATH=str(self.folder / "old"))
        self.assertIn("Open CASCADE 8.0 or newer (found 7.9.3", output)

    def test_missing_library_is_named_with_the_way_out(self):
        output = self.configure("-S", ".", "-DCMAKE_DISABLE_FIND_PACKAGE_OpenCASCADE=ON")
        self.assertIn("Open CASCADE", output)
        self.assertIn("cmake --preset", output)


if __name__ == "__main__":
    unittest.main()
