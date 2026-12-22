"""Installers and signatures of the release (R-APP-018 TC-1 in part: C1, C2, C4, C6, C7), without Windows, Debian or
a certificate.

What is made here and read back: the .hackcad document type of the macOS app, the Inno Setup script of the Windows
installer, the .deb with its menu entry and file type, the winget manifests with the installer's SHA-256, and the
signing steps that run only where their secrets are set. Compiling setup.exe, installing the .deb, and a Developer ID
or Windows signature are seen only on GitHub's runners with the secrets (the release workflow).
"""
import io
import os
import plistlib
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True

from pack import common, installers, macos  # noqa: E402

PACKAGE = ROOT / "tools" / "package.py"
SECRETS = ["MACOS_CERTIFICATE_P12", "MACOS_CERTIFICATE_PASSWORD", "MACOS_SIGNING_IDENTITY", "APPLE_ID",
           "APPLE_TEAM_ID", "APPLE_APP_PASSWORD", "WINDOWS_CERTIFICATE_PFX", "WINDOWS_CERTIFICATE_PASSWORD"]


def package(*arguments, environment=None):
    return subprocess.run([sys.executable, str(PACKAGE)] + [str(a) for a in arguments], capture_output=True,
                          text=True, check=False, env=environment)


def without_secrets():
    return {name: value for name, value in os.environ.items()
            if name not in SECRETS and not name.startswith("HACKCAD_")}


def linux_package(root, version="0.1.0"):
    """A Linux package as tools/package.py make lays it out, packed."""
    folder = root / common.folder_name(version, "linux-x64")
    (folder / "bin").mkdir(parents=True)
    (folder / "lib").mkdir()
    (folder / "bin" / "HackCAD").write_bytes(b"\x7fELF app")
    (folder / "bin" / "HackCAD").chmod(0o755)
    (folder / "HackCAD").write_text("#!/bin/sh\n", encoding="utf-8")
    (folder / "HackCAD").chmod(0o755)
    (folder / "lib" / "libQt6Core.so.6.12.1").write_bytes(b"\x7fELF lib")
    (folder / "lib" / "libQt6Core.so.6").symlink_to("libQt6Core.so.6.12.1")
    archive = root / common.archive_name(version, "linux-x64")
    common.write_tar(folder, archive)
    shutil.rmtree(folder)
    return archive


class DocumentType(unittest.TestCase):  # C4
    def test_the_mac_app_opens_hackcad_files(self):
        plist = plistlib.loads(macos.info_plist("0.1.0", "13.0"))
        self.assertEqual(plist["CFBundleIdentifier"], "org.hackpgh.hackcad")
        declared = plist["UTExportedTypeDeclarations"][0]
        self.assertEqual(declared["UTTypeTagSpecification"]["public.filename-extension"], ["hackcad"])
        self.assertEqual(plist["CFBundleDocumentTypes"][0]["LSItemContentTypes"], [declared["UTTypeIdentifier"]])
        self.assertEqual(plist["CFBundleDocumentTypes"][0]["CFBundleTypeRole"], "Editor")
        self.assertEqual(plist["LSMinimumSystemVersion"], "13.0")

    def test_linux_names_the_type_and_the_app_that_opens_it(self):
        self.assertIn('<glob pattern="*.hackcad"/>', installers.mime_type())
        self.assertIn('type="%s"' % installers.MIME, installers.mime_type())
        entry = installers.desktop_entry()
        self.assertIn("MimeType=%s;" % installers.MIME, entry)
        self.assertIn("Exec=hackcad %f", entry)  # the file double-clicked is the argument


class Windows(unittest.TestCase):
    def script(self, signed=False):
        return installers.inno_script(Path("C:/stage/HackCAD-0.1.0-windows-x64"), "0.1.0", "windows-x64",
                                      Path("C:/dist"), signed)

    def test_no_administrator_unless_one_chooses_all_users(self):  # C2
        script = self.script()
        self.assertIn("PrivilegesRequired=lowest", script)
        self.assertIn("PrivilegesRequiredOverridesAllowed=dialog", script)
        self.assertIn("DefaultDirName={autopf}\\HackCAD", script)  # the user's or all users' programs
        self.assertNotRegex(script, r"(?m)^Root: HK(LM|CU)")  # HKA follows the choice

    def test_everything_of_the_package_and_the_file_type(self):  # C3, C4
        script = self.script()
        self.assertIn('Source: "%s\\*"' % Path("C:/stage/HackCAD-0.1.0-windows-x64"), script)
        self.assertIn("recursesubdirs", script)
        self.assertIn('Subkey: "Software\\Classes\\.hackcad"; ValueType: string; ValueName: ""; '
                      'ValueData: "HackCAD.Project"', script)
        self.assertIn('ValueData: """{app}\\HackCAD.exe"" ""%1"""', script)
        self.assertIn("ChangesAssociations=yes", script)
        self.assertIn("OutputBaseFilename=HackCAD-0.1.0-windows-x64-setup", script)
        self.assertIn("AppId={%s" % installers.APP_ID, script)  # an update replaces the same app

    def test_removal_keeps_the_members_files(self):  # C6
        script = self.script()
        self.assertNotIn("[UninstallDelete]", script)
        self.assertNotIn("[InstallDelete]", script)
        self.assertNotRegex(script, r"\{(userappdata|localappdata|userdocs|commonappdata)\}")

    def test_signed_only_with_a_certificate(self):  # C1
        self.assertNotIn("SignTool", self.script(False))
        self.assertIn("SignTool=signtool", self.script(True))
        with mock.patch.dict(os.environ, without_secrets(), clear=True), \
                mock.patch("sys.stderr", new_callable=io.StringIO) as log:
            self.assertIsNone(installers.windows_signing())
        self.assertIn("::notice::Signing the Windows installer skipped: the secrets WINDOWS_CERTIFICATE_PFX", log.getvalue())
        with mock.patch.dict(os.environ, {"HACKCAD_WINDOWS_CERTIFICATE": "c.pfx",
                                          "HACKCAD_WINDOWS_CERTIFICATE_PASSWORD": "p"}):
            command = installers.windows_signing()
        self.assertEqual(command[:2], ["signtool", "sign"])
        self.assertIn("/tr", command)  # time-stamped: the signature outlives the certificate

    def test_winget_manifests_carry_the_installers_checksum(self):  # C1, TC-1: the winget checksum
        with tempfile.TemporaryDirectory() as temporary:
            setup = Path(temporary) / "HackCAD-0.1.0-windows-x64-setup.exe"
            setup.write_bytes(b"MZ setup")
            url = "https://example.org/HackCAD-0.1.0-windows-x64-setup.exe"
            result = package("winget", setup, "--url", url, "--out", Path(temporary) / "winget")
            self.assertEqual(result.returncode, 0, result.stderr)
            files = sorted(path.name for path in (Path(temporary) / "winget").iterdir())
            self.assertEqual(files, ["HackPGH.HackCAD.installer.yaml", "HackPGH.HackCAD.locale.en-US.yaml",
                                     "HackPGH.HackCAD.yaml"])
            text = (Path(temporary) / "winget" / "HackPGH.HackCAD.installer.yaml").read_text(encoding="utf-8")
            self.assertIn("InstallerSha256: %s\n" % common.sha256(setup).upper(), text)
            self.assertIn("InstallerUrl: %s\n" % url, text)
            self.assertIn("InstallerType: inno\n", text)
            self.assertIn("  - hackcad\n", text)
            for name in files:
                content = (Path(temporary) / "winget" / name).read_text(encoding="utf-8")
                self.assertIn("PackageVersion: 0.1.0\n", content)
                self.assertTrue(content.endswith("ManifestVersion: 1.6.0\n"))


class Debian(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        result = package("installer", linux_package(self.root), "--out", self.root / "dist")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.deb = Path(result.stdout.strip())
        self.members = installers.read_ar(self.deb)

    def tearDown(self):
        self.temporary.cleanup()

    def files(self):
        with tarfile.open(fileobj=io.BytesIO(self.members["data.tar.gz"])) as tar:
            return {member.name: member for member in tar.getmembers()}

    def test_a_deb_as_dpkg_reads_it(self):
        self.assertEqual(self.deb.name, "hackcad_0.1.0_amd64.deb")
        self.assertEqual(list(self.members), ["debian-binary", "control.tar.gz", "data.tar.gz"])
        self.assertEqual(self.members["debian-binary"], b"2.0\n")
        with tarfile.open(fileobj=io.BytesIO(self.members["control.tar.gz"])) as tar:
            names = tar.getnames()
            control = tar.extractfile("./control").read().decode("utf-8")
        self.assertEqual(names, [".", "./control"])  # no maintainer scripts: removal deletes only its files (C6)
        self.assertRegex(control, r"(?m)^Package: hackcad\nVersion: 0\.1\.0\nArchitecture: amd64\n")
        self.assertRegex(control, r"(?m)^Installed-Size: \d+$")
        self.assertRegex(control, r"(?m)^Description: .+\n( .+\n)+$")

    def test_the_package_the_command_the_menu_and_the_file_type(self):  # C3, C4
        files = self.files()
        self.assertTrue(all(member.uid == 0 and member.uname == "root" for member in files.values()))
        self.assertEqual(files["./opt/hackcad/bin/HackCAD"].mode, 0o755)
        self.assertEqual(files["./opt/hackcad/lib/libQt6Core.so.6"].linkname, "libQt6Core.so.6.12.1")
        self.assertEqual(files["./usr/bin/hackcad"].linkname, "/opt/hackcad/HackCAD")
        self.assertIn("./usr/share/applications/org.hackpgh.HackCAD.desktop", files)
        self.assertIn("./usr/share/mime/packages/org.hackpgh.HackCAD.xml", files)
        self.assertFalse([name for name in files if name.startswith(("./home", "./root", "./etc", "./var"))])

    def test_dpkg_reads_it_where_dpkg_is(self):
        if not shutil.which("dpkg-deb"):
            self.skipTest("dpkg-deb is on Debian and Ubuntu (the release workflow runs it)")
        info = subprocess.run(["dpkg-deb", "--info", self.deb], capture_output=True, text=True, check=False)
        self.assertEqual(info.returncode, 0, info.stderr)

    def test_the_mac_package_has_no_installer(self):
        result = package("installer", self.root / "HackCAD-0.1.0-macos-arm64.zip", "--out", self.root / "dist")
        self.assertEqual(result.returncode, 1)
        self.assertIn("no installer", result.stderr)


class Signing(unittest.TestCase):  # C1: what runs with and without Apple's secrets
    def test_ad_hoc_without_an_identity_developer_id_with_one(self):
        self.assertEqual(macos.sign_command("A.app", None),
                         ["codesign", "--force", "--sign", "-", "--timestamp=none", "A.app"])
        signed = macos.sign_command("A.app", "Developer ID Application: X (TEAM)")
        self.assertIn("runtime", signed)  # the hardened runtime, which notarisation requires
        self.assertIn("--timestamp", signed)
        with mock.patch.dict(os.environ, without_secrets(), clear=True):
            self.assertIsNone(macos.signing_identity())

    def test_notarising_is_skipped_with_a_notice_without_the_secrets(self):
        with tempfile.TemporaryDirectory() as temporary:
            archive = Path(temporary) / "HackCAD-0.1.0-macos-arm64.zip"
            archive.write_bytes(b"zip")
            result = package("notarise", archive, environment=without_secrets())
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("::notice::Notarising the macOS app skipped: the secrets MACOS_CERTIFICATE_P12", result.stderr)
            self.assertEqual(archive.read_bytes(), b"zip")


class Workflow(unittest.TestCase):
    def setUp(self):
        self.text = (ROOT / ".github" / "workflows" / "release.yml").read_text(encoding="utf-8")

    def test_each_secret_is_named_in_the_header_and_given_only_to_its_step(self):
        header = self.text.split("\nname:", 1)[0]
        for secret in SECRETS:
            self.assertIn(secret, header)
            self.assertEqual(len(re.findall(r"\$\{\{ secrets\.%s \}\}" % secret, self.text)), 1, secret)
        self.assertNotRegex(self.text, r"(?m)^    env:\n(?:      .*\n)*      \w+: \$\{\{ secrets\.")  # no job-wide secret

    def test_signing_steps_go_on_with_a_notice_without_their_secrets(self):
        for step in ("Signing certificate (macOS)", "Signing certificate (Windows)"):
            body = self.text.split("name: %s" % step, 1)[1].split("\n      - ", 1)[0]
            self.assertIn("::notice::", body)
            self.assertIn("exit 0", body)
        self.assertNotIn("continue-on-error", self.text)

    def test_installers_after_the_package_check_and_before_it_is_kept(self):
        steps = ["tools/package.py check dist", "tools/package.py notarise dist", "tools/package.py installer dist",
                 "name: Check the installer", "dpkg-deb --info", "name: package-${{ matrix.preset }}"]
        places = [self.text.index(step) for step in steps]
        self.assertEqual(places, sorted(places))
        self.assertIn("dist/hackcad_*.deb", self.text)
        self.assertIn("tools/package.py winget", self.text)
        self.assertNotIn("winget-pkgs", self.text)  # submitting to winget is a person's pull request


if __name__ == "__main__":
    unittest.main()
