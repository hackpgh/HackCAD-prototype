"""The release workflow and the packaging tools without a build (R-APP-910 TC-1 in part: C1, C2, C7, C9; and the
parts of TC-2 that need no app: C4, C8).

What only GitHub can show (a tag pushed, three runners, a release made) is read from the workflow's text here; the
tag filter is tried on tags. Python has no YAML reader of its own.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True

from pack import check, common, licences, linux, macos  # noqa: E402

PACKAGE = ROOT / "tools" / "package.py"
MANIFEST = json.loads((ROOT / "vcpkg.json").read_text(encoding="utf-8"))
ACCEPTED = ["v0.0.1", "v0.1.0", "v1.0.0", "v1.2.3", "v10.20.30"]
REFUSED = ["v0.1.0-rc", "v0.0.3-rc", "v0.1.0-rc.1", "v0.1", "v1", "0.1.0", "release-0.1.0", "v0.1.0.1", "v0.1.0+build",
           "V0.1.0", "v0.1.x", "vv0.1.0", "v.1.0", ""]


def job(text, name):
    """The text of one job: its key and everything indented under it."""
    return re.search(r"^  %s:\n((?:    .*\n|\n)+)" % name, text, re.M).group(1)


def github_pattern(pattern):
    """A regular expression for one of GitHub's tag patterns: * any run of characters but /, ? and + repeat what is
    before them, [] a class; everything else is itself, and the whole tag must match."""
    out, index = "", 0
    while index < len(pattern):
        char = pattern[index]
        if char == "[":
            end = pattern.index("]", index)
            out += pattern[index:end + 1]
            index = end + 1
            continue
        out += {"*": "[^/]*", "?": "?", "+": "+"}.get(char, re.escape(char))
        index += 1
    return re.compile("^%s$" % out)


def package(*arguments, cwd=None):
    return subprocess.run([sys.executable, str(PACKAGE)] + list(arguments), capture_output=True, text=True,
                          cwd=cwd, check=False)


class Workflow(unittest.TestCase):
    def setUp(self):
        self.text = (ROOT / ".github" / "workflows" / "release.yml").read_text(encoding="utf-8")

    def patterns(self):
        block = re.search(r"(?m)^on:\n  push:\n(?:    #.*\n)*    tags:\n((?:      - .*\n)+)(?=\S)", self.text)
        self.assertIsNotNone(block, "the workflow starts on pushed tags only")
        return [github_pattern(line.split("- ", 1)[1].strip().strip('"')) for line in block.group(1).splitlines()]

    def test_only_release_tags_start_a_run(self):  # C1, C9
        patterns = self.patterns()
        for tag in ACCEPTED:
            self.assertTrue(any(p.match(tag) for p in patterns), tag)
        for tag in REFUSED:
            self.assertFalse(any(p.match(tag) for p in patterns), tag)

    def test_the_tag_check_takes_exactly_the_release_tags(self):  # C9: what the pattern lets through, such as v01.0.0
        for tag in ACCEPTED:
            self.assertEqual(common.tag_version(tag)[0], tag[1:])
        for tag in REFUSED + ["v01.0.0", "v0.01.0", "v0.1.00"]:
            with self.assertRaises(ValueError, msg=tag):
                common.tag_version(tag)
        self.assertEqual(common.tag_version("v0.9.9"), ("0.9.9", True))  # a pre-release below 1.0.0 (C2)
        self.assertEqual(common.tag_version("v1.0.0"), ("1.0.0", False))

    def test_a_tag_the_check_refuses_builds_nothing(self):
        version = job(self.text, "version")
        self.assertIn('python3 tools/package.py version "$GITHUB_REF_NAME"', version)
        self.assertIn("if: needs.version.outputs.version != ''", job(self.text, "build"))

    def test_three_desktop_presets_build_test_pack_and_check(self):  # C1, C3
        build = job(self.text, "build")
        self.assertEqual(re.findall(r"preset: ([\w-]+), runner: (\w+)", build),
                         [("mac-arm64", "macos"), ("linux-x64", "ubuntu"), ("win-x64", "windows")])
        steps = ['cmake --build --preset "$PRESET"', 'ctest --preset "$PRESET"',
                 '"$PYTHON" tools/package.py make "build/$PRESET" --out dist',
                 '"$PYTHON" tools/package.py check dist/HackCAD-"$VERSION"-* --version "$VERSION"',
                 "name: package-${{ matrix.preset }}"]
        places = [build.index(step) for step in steps]
        self.assertEqual(places, sorted(places), "build, test, make, check, keep: in this order")
        self.assertIn("options: -DHACKCAD_VERSION=${{ needs.version.outputs.version }}", build)  # C5
        self.assertNotIn("continue-on-error", build)
        self.assertNotIn("if: ${{ !cancelled() }}\n        uses: actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752"
                         "f3646cd9 # v7.0.2\n        with:\n          name: package-", build)

    def test_only_a_run_whose_three_builds_passed_publishes(self):  # C2, C7
        publish = job(self.text, "publish")
        self.assertIn("needs: [version, build]", publish)
        self.assertNotIn("if:", publish.split("steps:")[0])  # no always(): a failed or skipped build stops it
        self.assertIn('gh run download "$GITHUB_RUN_ID" --pattern "package-*"', publish)
        self.assertIn('test "$(ls dist | wc -l)" -eq 5', publish)  # three archives, setup.exe and the .deb
        self.assertIn("python3 tools/package.py sums dist", publish)
        self.assertIn('if [ "$PRERELEASE" = true ]; then flags=(--prerelease); fi', publish)
        self.assertIn('gh release create "$GITHUB_REF_NAME"', publish)
        self.assertRegex(publish, r"--verify-tag .*\\\n.*\\\n\s+dist/\*\n")

    def test_the_build_job_names_its_interpreter_once_for_each_runner(self):
        build = job(self.text, "build")
        self.assertIn("PYTHON: ${{ runner.os == 'Windows' && 'python' || 'python3' }}", build)
        self.assertNotRegex(build, r"(?m)^\s*(?:run:\s*)?python3? ")  # as configure/action.yml: python on Windows
        self.assertIn('"$PYTHON" tools/package.py make', build)
        self.assertIn('"$PYTHON" tools/package.py check', build)

    def test_only_the_publishing_job_may_write(self):
        found = re.findall(r"(?m)^( *)permissions:\n((?:\1  [\w-]+: \w+\n)+)", self.text)
        self.assertEqual([(len(indent), body.split()) for indent, body in found],
                         [(0, ["contents:", "read"]), (4, ["actions:", "read", "contents:", "write"])])
        self.assertIn("contents: write", job(self.text, "publish"))
        self.assertIn("actions: read", job(self.text, "publish"))  # gh run download
        self.assertEqual(self.text.count("actions/checkout@"), self.text.count("persist-credentials: false"))


class Names(unittest.TestCase):
    def test_archives_of_the_three_systems(self):  # C2
        self.assertEqual([common.archive_name("0.1.0", common.label(system, processor)) for system, processor in
                          (("Darwin", "arm64"), ("Linux", "x86_64"), ("Windows", "AMD64"))],
                         ["HackCAD-0.1.0-macos-arm64.zip", "HackCAD-0.1.0-linux-x64.tar.gz",
                          "HackCAD-0.1.0-windows-x64.zip"])
        with self.assertRaises(common.PackageError):
            common.label("Darwin", "x86_64")

    def test_the_version_command(self):
        result = package("version", "v0.1.0")
        self.assertEqual((result.returncode, result.stdout), (0, "version=0.1.0\nprerelease=true\n"))
        result = package("version", "v0.1.0-rc")
        self.assertEqual(result.returncode, 2)
        self.assertEqual(result.stdout, "")

    def test_sums_match_every_file(self):  # C2, R-APP-018 C7: as sha256sum -c reads them
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            for name, content in (("HackCAD-0.1.0-linux-x64.tar.gz", b"a"), ("HackCAD-0.1.0-macos-arm64.zip", b"b"),
                                  ("HackCAD-0.1.0-windows-x64.zip", b""), ("notes.txt", b"c")):
                (folder / name).write_bytes(content)
            result = package("sums", str(folder))
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual((folder / "SHA256SUMS").read_text(encoding="utf-8"), (
                "ca978112ca1bbdcafac231b39a23dc4da786eff8147c4e72b9807785afee48bb  HackCAD-0.1.0-linux-x64.tar.gz\n"
                "3e23e8160039594a33894f6564e1b1348bbd7a0088d42c4acb73eeaed59c009d  HackCAD-0.1.0-macos-arm64.zip\n"
                "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855  HackCAD-0.1.0-windows-x64.zip\n"
                "2e7d2c03a9507ae265ecf5b5356885a53393a2029d241394997265a1a25aefc6  notes.txt\n"))
            self.assertEqual(package("sums", str(folder / "none")).returncode, 1)


class Contents(unittest.TestCase):
    """The look at an unpacked package (TC-2, C4, C8), on a folder laid out like one."""

    def lay_out(self, root, which="linux-x64", version="0.0.1"):
        folder = root / common.folder_name(version, which)
        (folder / "lib").mkdir(parents=True)
        (folder / "licenses").mkdir()
        (folder / "INSTALL.txt").write_text(common.install_text(which, version), encoding="utf-8")
        for library in common.manifest_libraries(MANIFEST) + sorted(common.FONTS) + ["README"]:
            (folder / "licenses" / ("%s.txt" % library)).write_text("text", encoding="utf-8")
        for name in ("libQt6Core.so.6", "libTKernel.so.8.0", "libplanegcs.so.26.3"):
            (folder / "lib" / name).write_bytes(b"\x7fELF")
        return folder

    def test_a_complete_package(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = self.lay_out(Path(temporary))
            self.assertEqual(check.contents(folder, "linux-x64", "0.0.1", MANIFEST), [])

    def test_the_licence_of_each_library_of_the_manifest(self):  # TC-2: not the test library
        self.assertEqual(common.manifest_libraries(MANIFEST), ["dawn", "eigen3", "opencascade", "planegcs", "qtbase"])
        with tempfile.TemporaryDirectory() as temporary:
            folder = self.lay_out(Path(temporary))
            (folder / "licenses" / "opencascade.txt").unlink()
            self.assertEqual(check.contents(folder, "linux-x64", "0.0.1", MANIFEST),
                             ["licenses/opencascade.txt is missing"])

    def test_the_licence_of_the_font(self):
        self.assertIn("SIL OPEN FONT LICENSE", common.FONTS["inter"].read_text(encoding="utf-8").upper())
        with tempfile.TemporaryDirectory() as temporary:
            folder = self.lay_out(Path(temporary))
            (folder / "licenses" / "inter.txt").unlink()
            self.assertEqual(check.contents(folder, "linux-x64", "0.0.1", MANIFEST), ["licenses/inter.txt is missing"])

    def test_install_text_of_its_version(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = self.lay_out(Path(temporary))
            (folder / "INSTALL.txt").write_text(common.install_text("linux-x64", "0.0.2"), encoding="utf-8")
            self.assertEqual(check.contents(folder, "linux-x64", "0.0.1", MANIFEST),
                             ["INSTALL.txt is missing or does not name version 0.0.1"])

    @unittest.skipIf(os.name == "nt", "links need rights on Windows")
    def test_the_lgpl_libraries_as_files_of_their_own(self):  # C8: a link alone is not a library
        with tempfile.TemporaryDirectory() as temporary:
            folder = self.lay_out(Path(temporary))
            (folder / "lib" / "libTKernel.so.8.0").unlink()
            (folder / "lib" / "libTKernel.so.8.0").symlink_to("libQt6Core.so.6")
            (folder / "lib" / "libplanegcs.so.26.3").unlink()
            self.assertEqual(check.contents(folder, "linux-x64", "0.0.1", MANIFEST),
                             ["no shared library file of Open CASCADE", "no shared library file of PlaneGCS"])

    def test_never_the_test_library_or_microsofts_shader_compiler(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = self.lay_out(Path(temporary), "windows-x64")
            for name in ("Qt6Core.dll", "TKernel.dll", "planegcs.dll", "gtest.dll", "dxcompiler.dll", "dxil.dll"):
                (folder / name).write_bytes(b"MZ")
            self.assertEqual(sorted(check.contents(folder, "windows-x64", "0.0.1", MANIFEST)),
                             ["dxcompiler.dll must not be shipped", "dxil.dll must not be shipped",
                              "gtest.dll must not be shipped"])

    def test_a_folder_of_another_name(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = self.lay_out(Path(temporary), version="0.0.2")
            self.assertIn("the archive unpacks to HackCAD-0.0.2-linux-x64, not HackCAD-0.0.1-linux-x64",
                          check.contents(folder, "linux-x64", "0.0.1", MANIFEST))

    def test_archives_unpack_to_their_one_folder(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            folder = self.lay_out(root / "made")
            for archive, write in ((root / "HackCAD-0.0.1-linux-x64.tar.gz", common.write_tar),
                                   (root / "HackCAD-0.0.1-windows-x64.zip", common.write_zip)):
                write(folder, archive)
                target = root / ("unpacked-" + archive.name)
                target.mkdir()
                unpacked = common.unpack(archive, target)
                self.assertEqual(unpacked.name, folder.name)
                self.assertTrue((unpacked / "lib" / "libQt6Core.so.6").is_file())

    def test_a_badly_named_archive_is_not_unpacked(self):
        problems, _ = check.check(Path("HackCAD-0.1.0-solaris-sparc.zip"), "0.1.0")
        self.assertEqual(problems, ["HackCAD-0.1.0-solaris-sparc.zip is not named HackCAD-<version>-<system>.zip or "
                                    ".tar.gz"])
        problems, _ = check.check(Path("HackCAD-0.1.0-linux-x64.tar.gz"), "0.2.0")
        self.assertEqual(problems, ["HackCAD-0.1.0-linux-x64.tar.gz is not the linux-x64 archive of version 0.2.0"])


class Licences(unittest.TestCase):
    """The licence files come from what vcpkg installed (C4)."""

    def port(self, installed, name, location):
        share = installed / "share" / name
        share.mkdir(parents=True)
        (share / "copyright").write_text("The %s licence\n" % name, encoding="utf-8")
        spdx = {"packages": [
            {"name": name, "versionInfo": "1.0", "licenseConcluded": "LGPL-2.1-only", "homepage": "https://example.org",
             "downloadLocation": "git+https://github.com/Microsoft/vcpkg@abc"},
            {"name": name + " source", "downloadLocation": location}]}
        (share / "vcpkg.spdx.json").write_text(json.dumps(spdx), encoding="utf-8")

    def test_each_port_with_its_source_and_its_files(self):
        with tempfile.TemporaryDirectory() as temporary:
            installed = Path(temporary) / "vcpkg_installed" / "x64-linux-dynamic"
            self.port(installed, "opencascade", "git+https://github.com/Open-Cascade-SAS/OCCT@V8_0_1")
            self.port(installed, "planegcs", "https://raw.githubusercontent.com/FreeCAD/FreeCAD/" + "b" * 40 + "/x.cpp")
            self.port(installed, "gtest", "git+https://github.com/google/googletest@v1")
            self.port(installed, "vcpkg-cmake", "NONE")
            info = installed.parent / "vcpkg" / "info"
            info.mkdir(parents=True)
            (info / "opencascade_8.0.1_x64-linux-dynamic.list").write_text(
                "x64-linux-dynamic/lib/libTKernel.so.8.0\nx64-linux-dynamic/include/a.hxx\n", encoding="utf-8")
            texts = dict(licences.vcpkg_licences(installed, {"libTKernel.so.8.0", "libQt6Core.so.6"}))
            self.assertEqual(sorted(texts), ["opencascade", "planegcs"])
            occt = texts["opencascade"]
            for line in ("opencascade 1.0", "Licence: LGPL-2.1-only", "Source: https://github.com/Open-Cascade-SAS/OCCT "
                         "(at V8_0_1)", "Built with the vcpkg recipe at https://github.com/Microsoft/vcpkg (at abc)",
                         "In this package: libTKernel.so.8.0", "The opencascade licence"):
                self.assertIn(line, occt)
            self.assertIn("Source: https://github.com/FreeCAD/FreeCAD (at %s)" % ("b" * 40), texts["planegcs"])
            self.assertIn("overlay port ports/planegcs", texts["planegcs"])

    def test_a_library_of_the_manifest_without_a_licence_stops_the_package(self):
        with tempfile.TemporaryDirectory() as temporary:
            installed = Path(temporary) / "installed"
            self.port(installed, "opencascade", "NONE")
            inputs = {"vcpkg": str(installed), "qt_prefix": "", "version": "0.0.1"}
            with self.assertRaisesRegex(common.PackageError, "no licence text of dawn, eigen3, planegcs, qtbase"):
                licences.write_licences(Path(temporary) / "licenses", inputs, MANIFEST, set())

    def test_the_readme_names_the_lgpl_files_and_open_cascade(self):
        text = licences.readme("0.0.1", "6.12.1", MANIFEST, {"QtCore", "libTKernel.8.0.1.dylib", "libplanegcs.26.3.dylib"})
        for part in ("under the MIT licence", "- Qt 6.12.1 (LGPL-3.0): QtCore",
                     "(LGPL-2.1 with the Open CASCADE exception): libTKernel.8.0.1.dylib",
                     "(LGPL-2.1 or later): libplanegcs.26.3.dylib", "HackCAD uses Open CASCADE Technology",
                     "codesign --force --deep --sign - HackCAD.app"):
            self.assertIn(part, text)


class Tools(unittest.TestCase):
    def test_install_notes_of_the_three_systems(self):  # C4
        for which, words in (("macos-arm64", "Open Anyway"), ("linux-x64", "tar -xzf HackCAD-0.0.1-linux-x64.tar.gz"),
                             ("windows-x64", "Run anyway")):
            text = common.install_text(which, "0.0.1")
            self.assertIn("0.0.1", text)
            self.assertIn(words, text)
            self.assertNotIn("{version}", text)

    def test_plugins_by_name_and_a_missing_one_stops_the_package(self):
        with tempfile.TemporaryDirectory() as temporary:
            plugins = Path(temporary)
            for name in ("platforms/libqxcb.so", "platforms/libqwayland.so", "platforminputcontexts/libcompose.so",
                         "platforminputcontexts/libibus.so", "tls/libqopensslbackend.so", "tls/libqcertonly.so"):
                (plugins / name).parent.mkdir(exist_ok=True)
                (plugins / name).write_bytes(b"")
            chosen = [(folder, path.name) for folder, path in common.select_plugins(plugins, "linux-x64")]
            self.assertEqual(chosen, [("platforminputcontexts", "libcompose.so"), ("platforminputcontexts", "libibus.so"),
                                      ("platforms", "libqxcb.so"), ("tls", "libqopensslbackend.so")])
            (plugins / "platforms" / "libqxcb.so").unlink()
            with self.assertRaisesRegex(common.PackageError, "platforms/qxcb is missing"):
                common.select_plugins(plugins, "linux-x64")

    @unittest.skipUnless(shutil.which("sh"), "no sh")
    def test_the_linux_start_script(self):
        with tempfile.TemporaryDirectory() as temporary:
            script = Path(temporary) / "HackCAD"
            script.write_text(linux.LAUNCHER, encoding="utf-8")
            self.assertEqual(subprocess.run(["sh", "-n", str(script)], capture_output=True, check=False).returncode, 0)
        self.assertIn('exec "$here/bin/HackCAD" "$@"', linux.LAUNCHER)

    def test_what_the_app_loaded_and_from_where(self):  # C3: nothing from the build computer's folders
        stderr = ("dyld[42]: <683C98FA-1035-33B3-B156-45AB00B093CD> /tmp/p/HackCAD.app/Contents/MacOS/HackCAD\n"
                  "dyld[42]: /usr/lib/libc++.1.dylib\n"
                  "dyld[42]: move loaded to delayed: LocalAuthentication\n"
                  "dyld[42]: <51E9EFF1-0A52-314B-A567-B2D35A73734B> /x/build/vcpkg_installed/lib/libTKernel.dylib\n")
        self.assertEqual(macos.loaded(stderr), ["/tmp/p/HackCAD.app/Contents/MacOS/HackCAD", "/usr/lib/libc++.1.dylib",
                                                "/x/build/vcpkg_installed/lib/libTKernel.dylib"])
        self.assertEqual(linux.loaded("     12:\tcalling init: /opt/p/lib/libQt6Core.so.6\n"),
                         ["/opt/p/lib/libQt6Core.so.6"])
        folder = Path("/opt/p")
        self.assertFalse(check.foreign("/opt/p/lib/libQt6Core.so.6", folder))
        self.assertFalse(check.foreign("/usr/lib/libc++.1.dylib", folder))
        self.assertTrue(check.foreign("/x/build/vcpkg_installed/lib/libTKernel.dylib", folder))
        self.assertTrue(check.foreign(str(Path.home() / "Qt" / "6.12.1" / "lib" / "libQt6Core.so.6"), folder))

    def test_the_tools_compile(self):
        for path in [PACKAGE] + sorted((ROOT / "tools" / "pack").glob("*.py")):
            compile(path.read_text(encoding="utf-8"), str(path), "exec")


if __name__ == "__main__":
    unittest.main()
