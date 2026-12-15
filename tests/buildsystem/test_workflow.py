"""What can be read from the workflow without running it (R-APP-904 C1, C2, C4-C6; R-APP-905 C1, C4; R-APP-915 C5; R-VIEW-001 TC-1).

Python has no YAML reader of its own, so these look at the text.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def job(text, name):
    """The text of one job: its key and everything indented under it."""
    return re.search(r"^  %s:\n((?:    .*\n|\n)+)" % name, text, re.M).group(1)


class Workflow(unittest.TestCase):
    def setUp(self):
        self.text = (ROOT / ".github" / "workflows" / "ci.yml").read_text()
        self.configure = (ROOT / ".github" / "actions" / "configure" / "action.yml").read_text()

    def test_runs_on_every_push_and_pull_request(self):
        self.assertRegex(self.text, r"(?m)^on:\n  push:\n  pull_request:\n(?=\S)")  # no branch is left out

    def test_one_job_per_preset_and_none_stops_another(self):
        build = job(self.text, "build")
        self.assertEqual(re.findall(r"preset: ([\w-]+), runner: (\w+)", build),
                         [("mac-arm64", "macos"), ("linux-x64", "ubuntu"), ("win-x64", "windows")])
        self.assertIn("fail-fast: false", build)
        for command in ('cmake --build --preset "$PRESET"', 'ctest --preset "$PRESET"'):
            self.assertIn(command, build)
        self.assertIn('cmake --preset "$PRESET"', self.configure)

    def test_results_are_kept_when_tests_fail(self):
        step = job(self.text, "build").split("- name: Keep the test results")[1].split("- name:")[0]
        for part in ("if: ${{ !cancelled() }}", "junit.xml", "ctest.log", "retention-days: 14"):
            self.assertIn(part, step)

    def test_pictures_of_the_acceptance_steps_are_listed_and_offered(self):  # R-APP-907 C4, C5
        build = job(self.text, "build")
        listing = build.split("- name: List the acceptance steps")[1].split("- name:")[0]
        for part in ("if: ${{ !cancelled() }}", 'python3 tools/baselines.py report "build/$PRESET/acceptance"', "GITHUB_STEP_SUMMARY"):
            self.assertIn(part, listing)
        step = build.split("- name: Keep the pictures of the acceptance steps")[1].split("- name:")[0]
        for part in ("if: ${{ !cancelled() }}", "name: acceptance-${{ matrix.preset }}",
                     "path: build/${{ matrix.preset }}/acceptance", "retention-days: 14"):
            self.assertIn(part, step)

    def test_pictures_of_the_screens_are_offered(self):
        step = job(self.text, "build").split("- name: Keep the pictures of the screens")[1].split("- name:")[0]
        for part in ("if: ${{ !cancelled() }}", "name: screens-${{ matrix.preset }}",
                     "path: build/${{ matrix.preset }}/screens\n", "if-no-files-found: error"):
            self.assertIn(part, step)

    def test_the_3d_view_is_tested_without_a_graphics_device(self):
        build = job(self.text, "build")
        self.assertIn("HACKCAD_REQUIRE_GRAPHICS: ${{ matrix.preset != 'mac-arm64' && '1' || '0' }}", build)
        self.assertIn("xvfb-run", build)
        packages = (ROOT / "tools" / "ci" / "linux_packages.sh").read_text()
        for package in ("libvulkan1", "mesa-vulkan-drivers", "xvfb", "xauth"):
            self.assertIn(package, packages)
        self.assertIn("-DHACKCAD_BUILD_SHELL=OFF", job(self.text, "sanitizers"))  # which leaves Dawn out

    def test_cache_key_names_preset_baseline_and_manifest(self):
        keys = re.findall(r"\bkey: (.*)", self.configure)
        self.assertEqual(len(keys), 2)
        self.assertEqual(keys[0], keys[1])
        for part in ("inputs.preset", "steps.vcpkg.outputs.baseline", "hashFiles('vcpkg.json')"):
            self.assertIn(part, keys[0])

    def test_sanitizers_run_the_core_tests(self):
        sanitizers = job(self.text, "sanitizers")
        self.assertIn("-DHACKCAD_SANITIZE=ON", sanitizers)
        self.assertIn("ctest --preset linux-x64 -L core", sanitizers)

    def test_nothing_fails_silently(self):
        self.assertNotIn("continue-on-error", self.text + self.configure)

    def test_workflow_may_only_read(self):
        self.assertEqual(re.findall(r"(?m)^ *permissions:.*\n((?: +[\w-]+: \w+\n)*)", self.text), ["  contents: read\n"])
        self.assertEqual(self.text.count("actions/checkout@"), self.text.count("persist-credentials: false"))


if __name__ == "__main__":
    unittest.main()
