"""Installers made from the packages of R-APP-910 (R-APP-018): what a computer needs to open a double-clicked .hackcad
file with HackCAD (C4), an installer for Windows that needs no administrator (C2), a .deb for Linux, the manifests winget
reads, and the signatures, which are made only where the release workflow was given a certificate.

Nothing here removes a member's projects, settings or recovery files: they live in the member's own folders, which no
installer writes and no uninstaller deletes (C6). Made and read here without Windows or Debian; the release build on
GitHub is the first to compile the Windows installer and to install the .deb.
"""
import gzip
import io
import os
import shutil
import sys
import tarfile
import tempfile
from pathlib import Path

from . import common

EXTENSION = "hackcad"
TYPE = "org.hackpgh.hackcad.project"
MIME = "application/x-hackcad"
DESKTOP = "org.hackpgh.HackCAD"
APP_ID = "{07863204-6923-484D-91EA-9A86F9F55951}"  # never changes: Windows knows an installed HackCAD by it
PROJECT = "https://github.com/hackpgh/HackCAD-prototype"
WINGET_ID = "HackPGH.HackCAD"
WINGET_SCHEMA = "1.6.0"
DEB_ARCH = {"x64": "amd64", "arm64": "arm64"}


def document_types():
    """The keys of Info.plist that make macOS open .hackcad files with the app (C4)."""
    return {
        "CFBundleDocumentTypes": [{"CFBundleTypeName": "HackCAD project", "CFBundleTypeRole": "Editor",
                                   "LSHandlerRank": "Owner", "LSItemContentTypes": [TYPE]}],
        "UTExportedTypeDeclarations": [{
            "UTTypeIdentifier": TYPE, "UTTypeDescription": "HackCAD project",
            "UTTypeConformsTo": ["public.data", "public.content"],
            "UTTypeTagSpecification": {"public.filename-extension": [EXTENSION], "public.mime-type": MIME}}]}


def skipped(what, secrets):
    """Writes the line the release log shows where a signature is not made because its secrets were not given (on
    stderr: stdout names the file made). GitHub reads ::notice:: on either."""
    line = "::notice::%s skipped: the secrets %s are not set" % (what, ", ".join(secrets))
    print(line, file=sys.stderr)
    return line


# Windows -----------------------------------------------------------------------------------------------------------

def setup_name(version, which):
    """HackCAD-<version>-windows-x64-setup, the installer's name without .exe."""
    return "%s-setup" % common.folder_name(version, which)


def inno_script(folder, version, which, out, signed):
    """The Inno Setup script of the installer of an unpacked Windows package.

    Installs for this user only without asking for an administrator; one who is chooses all users in the first
    dialog (C2: PrivilegesRequiredOverridesAllowed). HKA is the user's or the computer's registry accordingly."""
    lines = [
        "; Made by tools/package.py installer (R-APP-018). Compile with Inno Setup 6: iscc <this file>.",
        "[Setup]",
        "AppId={%s" % APP_ID,
        "AppName=HackCAD", "AppVersion=%s" % version, "AppPublisher=HackPGH", "AppPublisherURL=%s" % PROJECT,
        "AppSupportURL=%s/issues" % PROJECT,
        "DefaultDirName={autopf}\\HackCAD", "DisableProgramGroupPage=yes", "DisableDirPage=auto",
        "PrivilegesRequired=lowest", "PrivilegesRequiredOverridesAllowed=dialog",
        "ArchitecturesAllowed=x64compatible", "ArchitecturesInstallIn64BitMode=x64compatible",
        "ChangesAssociations=yes", "CloseApplications=yes", "UninstallDisplayIcon={app}\\HackCAD.exe",
        "OutputDir=%s" % Path(out), "OutputBaseFilename=%s" % setup_name(version, which),
        "Compression=lzma2", "SolidCompression=yes", "WizardStyle=modern"]
    if signed:  # iscc /Ssigntool=… names the command; the installer and its uninstaller are signed
        lines += ["SignTool=signtool", "SignedUninstaller=yes"]
    classes = "Software\\Classes\\"
    lines += [
        "", "[Files]",
        'Source: "%s\\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion' % Path(folder),
        "", "[Icons]",
        'Name: "{autoprograms}\\HackCAD"; Filename: "{app}\\HackCAD.exe"',
        "", "[Registry]",
        'Root: HKA; Subkey: "%s.%s"; ValueType: string; ValueName: ""; ValueData: "HackCAD.Project"; '
        'Flags: uninsdeletevalue' % (classes, EXTENSION),
        'Root: HKA; Subkey: "%sHackCAD.Project"; ValueType: string; ValueName: ""; ValueData: "HackCAD project"; '
        'Flags: uninsdeletekey' % classes,
        'Root: HKA; Subkey: "%sHackCAD.Project\\DefaultIcon"; ValueType: string; ValueName: ""; '
        'ValueData: "{app}\\HackCAD.exe,0"' % classes,
        'Root: HKA; Subkey: "%sHackCAD.Project\\shell\\open\\command"; ValueType: string; ValueName: ""; '
        'ValueData: """{app}\\HackCAD.exe"" ""%%1"""' % classes,
        "", "[Run]",
        'Filename: "{app}\\HackCAD.exe"; Description: "Start HackCAD"; Flags: nowait postinstall skipifsilent', ""]
    return "\n".join(lines)


def inno_compiler():
    """iscc of Inno Setup 6, on the PATH or where its installer puts it."""
    found = shutil.which("iscc")
    if found:
        return found
    for base in (os.environ.get("ProgramFiles(x86)"), os.environ.get("ProgramFiles")):
        if base and (Path(base) / "Inno Setup 6" / "ISCC.exe").is_file():
            return str(Path(base) / "Inno Setup 6" / "ISCC.exe")
    raise common.PackageError("Inno Setup 6 (iscc) is not installed")


def windows_signing():
    """The signtool command for a certificate the workflow wrote out, or None (the log says it was skipped)."""
    certificate = os.environ.get("HACKCAD_WINDOWS_CERTIFICATE")
    if not certificate:
        skipped("Signing the Windows installer", ["WINDOWS_CERTIFICATE_PFX", "WINDOWS_CERTIFICATE_PASSWORD"])
        return None
    return ["signtool", "sign", "/fd", "SHA256", "/td", "SHA256", "/tr", "http://timestamp.digicert.com",
            "/f", certificate, "/p", os.environ.get("HACKCAD_WINDOWS_CERTIFICATE_PASSWORD", "")]


def windows_installer(folder, version, which, out):
    """Compiles HackCAD-<version>-windows-x64-setup.exe from an unpacked package into <out>."""
    signing = windows_signing()
    if signing:
        common.run(signing + [str(Path(folder) / "HackCAD.exe")])
    script = Path(out) / ("%s.iss" % setup_name(version, which))
    common.write_text(script, inno_script(folder, version, which, out, signing is not None), "\r\n")
    command = [inno_compiler(), "/Q"]
    if signing:
        command.append("/Ssigntool=%s $f" % " ".join('"%s"' % part for part in signing))
    common.run(command + [str(script)])
    script.unlink()
    return Path(out) / ("%s.exe" % setup_name(version, which))


def winget_manifests(version, url, sha256, which="windows-x64"):
    """The three files winget reads for one version (manifest schema 1.6), by file name. Sent to winget's own
    repository by a person: nothing here submits them."""
    head = "# Made by tools/package.py winget (R-APP-018).\nPackageIdentifier: %s\nPackageVersion: %s\n" % (
        WINGET_ID, version)
    tail = "ManifestVersion: %s\n" % WINGET_SCHEMA
    return {
        "%s.yaml" % WINGET_ID: head + "DefaultLocale: en-US\nManifestType: version\n" + tail,
        "%s.installer.yaml" % WINGET_ID: head + (
            "InstallerType: inno\nInstallModes:\n  - interactive\n  - silent\nUpgradeBehavior: install\n"
            "FileExtensions:\n  - %s\nInstallers:\n  - Architecture: %s\n    InstallerUrl: %s\n"
            "    InstallerSha256: %s\nManifestType: installer\n") % (
            EXTENSION, which.split("-")[1], url, sha256.upper()) + tail,
        "%s.locale.en-US.yaml" % WINGET_ID: head + (
            "PackageLocale: en-US\nPublisher: HackPGH\nPublisherUrl: %s\nPackageName: HackCAD\n"
            "PackageUrl: %s\nLicense: Not chosen yet (test version)\n"
            "ShortDescription: Design parts for 3D printing, laser cutting and CNC.\n"
            "ManifestType: defaultLocale\n") % (PROJECT, PROJECT) + tail}


# Linux --------------------------------------------------------------------------------------------------------------

def desktop_entry():
    """The menu entry, which also says the app opens .hackcad files (C4)."""
    return ("[Desktop Entry]\nType=Application\nName=HackCAD\nComment=Design parts for 3D printing, laser cutting "
            "and CNC\nExec=hackcad %%f\nTerminal=false\nCategories=Graphics;Engineering;\nMimeType=%s;\n" % MIME)


def mime_type():
    """The shared-mime-info entry that names .hackcad files."""
    return ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<mime-info xmlns="http://www.freedesktop.org/standards/shared-mime-info">\n'
            '  <mime-type type="%s">\n    <comment>HackCAD project</comment>\n'
            '    <glob pattern="*.%s"/>\n  </mime-type>\n</mime-info>\n' % (MIME, EXTENSION))


def deb_control(version, which, size):
    """The control file. Depends is left out: the app takes from the system only what every desktop has, as the
    .tar.gz does."""
    return ("Package: hackcad\nVersion: %s\nArchitecture: %s\nMaintainer: HackPGH <%s/issues>\nInstalled-Size: %d\n"
            "Section: graphics\nPriority: optional\nHomepage: %s\n"
            "Description: Design parts for 3D printing, laser cutting and CNC\n"
            " HackCAD, a test version, in /opt/hackcad. Your projects and settings stay in your home\n"
            " folder, also when the package is removed.\n") % (
        version, DEB_ARCH[which.split("-")[1]], PROJECT, (size + 1023) // 1024, PROJECT)


def _tar_bytes(entries):
    """A .tar.gz of (TarInfo, bytes or None), owned by root as dpkg expects."""
    buffer = io.BytesIO()
    with gzip.GzipFile(fileobj=buffer, mode="wb", mtime=0) as packed, \
            tarfile.open(fileobj=packed, mode="w", format=tarfile.GNU_FORMAT) as tar:
        for info, data in entries:
            info.uid = info.gid = 0
            info.uname = info.gname = "root"
            tar.addfile(info, io.BytesIO(data) if data is not None else None)
    return buffer.getvalue()


def _entry(name, kind=tarfile.REGTYPE, data=None, mode=0o644, target=""):
    info = tarfile.TarInfo("./" + name if name else ".")
    info.type, info.mode, info.linkname = kind, mode, target
    info.size = len(data) if data is not None else 0
    return info, data


def deb_data(folder):
    """The files of the .deb: the package in /opt/hackcad, the command hackcad, the menu entry and the file type."""
    folder = Path(folder)
    entries, made = [_entry("", tarfile.DIRTYPE, mode=0o755)], set()
    size = 0

    def directory(name):
        parts = Path(name).parts
        for index in range(1, len(parts) + 1):
            path = "/".join(parts[:index])
            if path not in made:
                made.add(path)
                entries.append(_entry(path, tarfile.DIRTYPE, mode=0o755))

    for path in sorted(folder.rglob("*")):
        name = "opt/hackcad/" + path.relative_to(folder).as_posix()
        directory(name if path.is_dir() and not path.is_symlink() else str(Path(name).parent))
        if path.is_symlink():
            entries.append(_entry(name, tarfile.SYMTYPE, mode=0o777, target=os.readlink(path)))
        elif path.is_file():
            data = path.read_bytes()
            size += len(data)
            entries.append(_entry(name, data=data, mode=0o755 if os.access(path, os.X_OK) else 0o644))
    directory("usr/bin")
    entries.append(_entry("usr/bin/hackcad", tarfile.SYMTYPE, mode=0o777, target="/opt/hackcad/HackCAD"))
    for name, text in (("usr/share/applications/%s.desktop" % DESKTOP, desktop_entry()),
                       ("usr/share/mime/packages/%s.xml" % DESKTOP, mime_type())):
        directory(str(Path(name).parent))
        entries.append(_entry(name, data=text.encode("utf-8")))
    return _tar_bytes(entries), size


def ar_member(name, data):
    """One member of an ar archive, as dpkg reads it."""
    header = "%-16s%-12d%-6d%-6d%-8s%-10d`\n" % (name, 0, 0, 0, "100644", len(data))
    return header.encode("ascii") + data + (b"\n" if len(data) % 2 else b"")


def deb(folder, version, which, out):
    """hackcad_<version>_<arch>.deb from an unpacked Linux package, made without dpkg. No maintainer scripts: the
    system's own triggers update the menu and the file types, and removing the package removes only its files (C6)."""
    data, size = deb_data(folder)
    control = _tar_bytes([_entry("", tarfile.DIRTYPE, mode=0o755),
                          _entry("control", data=deb_control(version, which, size).encode("utf-8"))])
    target = Path(out) / ("hackcad_%s_%s.deb" % (version, DEB_ARCH[which.split("-")[1]]))
    target.write_bytes(b"!<arch>\n" + ar_member("debian-binary", b"2.0\n") + ar_member("control.tar.gz", control)
                       + ar_member("data.tar.gz", data))
    return target


def read_ar(path):
    """The members of an ar archive by name (for the checks)."""
    content = Path(path).read_bytes()
    if not content.startswith(b"!<arch>\n"):
        raise common.PackageError("%s is not an ar archive" % path)
    members, index = {}, 8
    while index < len(content):
        header = content[index:index + 60].decode("ascii")
        size = int(header[48:58])
        members[header[:16].strip().rstrip("/")] = content[index + 60:index + 60 + size]
        index += 60 + size + size % 2
    return members


def installer(archive, out):
    """The installer of a package archive: setup.exe from the Windows package, a .deb from the Linux one. macOS has
    none: the app in its .zip is dragged into Applications."""
    archive = Path(archive)
    name = archive.name[:-len(".tar.gz")] if archive.name.endswith(".tar.gz") else archive.stem
    parts = name.split("-")
    if len(parts) < 4 or parts[0] != "HackCAD":
        raise common.PackageError("%s is not a package of tools/package.py make" % archive.name)
    version, which = parts[1], "-".join(parts[2:])
    if which.startswith("macos"):
        raise common.PackageError("%s has no installer: the app in the .zip is the macOS package" % archive.name)
    out = Path(out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="hackcad-installer-", dir=out) as temporary:
        folder = common.unpack(archive, Path(temporary))
        if which.startswith("windows"):
            return windows_installer(folder, version, which, out)
        return deb(folder, version, which, out)
