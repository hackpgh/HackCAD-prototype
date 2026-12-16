"""The manifest and the presets say what the build needs (R-APP-901 TC-1; R-APP-908 C1, C3)."""
import json
import os
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

TRIPLETS = {"mac-arm64": "arm64-osx-dynamic", "linux-x64": "x64-linux-dynamic", "win-x64": "x64-windows"}
PACKAGES = {"OpenCASCADE": "opencascade", "Eigen3": "eigen3", "GTest": "gtest", "Qt6": "qtbase",
            "Dawn": "dawn", "unofficial-planegcs": "planegcs"}
TOOLS = {"Python3", "Threads"}  # programs the build runs and what each system has, not libraries it links


def manifest_libraries(manifest):
    groups = [manifest["dependencies"]] + [f["dependencies"] for f in manifest["features"].values()]
    return {d if isinstance(d, str) else d["name"] for group in groups for d in group}


class Manifest(unittest.TestCase):
    def setUp(self):
        self.text = (ROOT / "vcpkg.json").read_text()
        self.presets = json.loads((ROOT / "CMakePresets.json").read_text())

    def test_one_pinned_baseline(self):
        baselines = re.findall(r'"builtin-baseline"\s*:\s*"([^"]*)"', self.text)
        self.assertEqual(len(baselines), 1)
        self.assertRegex(baselines[0], r"^[0-9a-f]{40}$")

    def test_every_library_the_build_looks_for_is_in_the_manifest(self):
        libraries = manifest_libraries(json.loads(self.text))
        files = [ROOT / "CMakeLists.txt"]
        for folder in ("cmake", "src", "tests"):
            files += [p for p in (ROOT / folder).rglob("*") if p.name == "CMakeLists.txt" or p.suffix == ".cmake"]
        wanted = set()
        for path in files:
            code = re.sub(r"#.*", "", path.read_text())
            wanted |= set(re.findall(r"(?:find_package|hackcad_find)\(\s*([\w-]+)", code)) - TOOLS
        self.assertIn("OpenCASCADE", wanted)
        for package in wanted:
            self.assertIn(PACKAGES.get(package, package), libraries, "find_package(%s) is not in vcpkg.json" % package)

    def test_three_presets_with_shared_triplets(self):
        configure = {p["name"]: p for p in self.presets["configurePresets"]}
        for name, triplet in TRIPLETS.items():
            self.assertEqual(configure[name]["cacheVariables"]["VCPKG_TARGET_TRIPLET"], triplet)
            for kind in ("buildPresets", "testPresets"):
                match = [p for p in self.presets[kind] if p["name"] == name]
                self.assertEqual([p["configurePreset"] for p in match], [name], kind)

    def test_smoke_presets_build_and_test_only_the_core(self):  # R-APP-908 C1, C3
        configure = {p["name"]: p for p in self.presets["configurePresets"]}
        tests = {p["name"]: p for p in self.presets["testPresets"]}
        for name in ("ios-arm64", "wasm"):
            self.assertEqual(configure[name]["cacheVariables"]["HACKCAD_BUILD_SHELL"], "OFF")
            self.assertEqual(tests[name]["filter"]["include"]["label"], "core")
            self.assertEqual(tests[name]["configurePreset"], name)
        self.assertEqual(configure["ios-arm64"]["cacheVariables"]["CMAKE_OSX_SYSROOT"], "iphonesimulator")
        self.assertIn("Emscripten.cmake", configure["wasm"]["cacheVariables"]["VCPKG_CHAINLOAD_TOOLCHAIN_FILE"])

    def test_patched_port_is_for_webassembly_only(self):  # R-APP-908; another system would build its libraries again
        port = "cmake/ports-wasm"
        using = [p["name"] for p in self.presets["configurePresets"] if port in json.dumps(p)]
        self.assertEqual(using, ["wasm"])
        self.assertNotIn(port, self.text)
        self.assertEqual([p.name for p in (ROOT / port).iterdir() if p.is_dir()], ["opencascade"])
        ours = re.findall(r"^\+(?!\+\+)(.+)", (ROOT / port / "opencascade" / "0006-include-mutex.patch").read_text(), re.M)
        self.assertEqual(ours, ["#include <mutex>"] * 2)

    def test_cmake_accepts_the_presets(self):
        done = subprocess.run([os.environ["CMAKE"], "--list-presets=all"], cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)


if __name__ == "__main__":
    unittest.main()
