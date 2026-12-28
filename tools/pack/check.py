"""The check of a package (R-APP-910 TC-2): unpacked into a temporary folder outside the build, it must hold INSTALL.txt,
a licence file for each library of the manifest, Qt, Open CASCADE and the other LGPL libraries as files of their own, and
nothing that is never shipped; on its own system the app must say the version with --version, loading no file from the
build computer's folders, and on macOS codesign must accept its signature.
"""
import json
import os
import platform
import re
import subprocess
import tempfile
from pathlib import Path

from . import common, linux, macos, windows

SYSTEMS = {"macos-arm64": macos, "linux-x64": linux, "windows-x64": windows}
NAME = re.compile(r"^HackCAD-(?P<version>\d+\.\d+\.\d+)-(?P<label>[a-z]+-[a-z0-9]+)(?P<ext>\.zip|\.tar\.gz)$")
PROGRAMS = {"macos-arm64": "HackCAD.app/Contents/MacOS/HackCAD", "linux-x64": "HackCAD", "windows-x64": "HackCAD.exe"}
# The shared files C8 names, as each system calls them.
SHARED = {
    "Qt": r"^(QtCore|libQt6Core\.so\.6|Qt6Core\.dll)$",
    "Open CASCADE": r"^(libTKernel\.[\d.]+dylib|libTKernel\.so\.[\d.]+|TKernel\.dll)$",
    "PlaneGCS": r"^(libplanegcs\.[\d.]+dylib|libplanegcs\.so\.[\d.]+|planegcs\.dll)$",
}


def host_label():
    """The package this computer can start, or None."""
    try:
        return common.label(platform.system(), platform.machine())
    except common.PackageError:
        return None


def contents(folder, which, version, manifest):
    """The problems a look at the files shows, on any computer."""
    problems = []
    if folder.name != common.folder_name(version, which):
        problems.append("the archive unpacks to %s, not %s" % (folder.name, common.folder_name(version, which)))
    install = folder / "INSTALL.txt"
    if not install.is_file() or version not in install.read_text(encoding="utf-8"):
        problems.append("INSTALL.txt is missing or does not name version %s" % version)
    licences = folder / "licenses"
    for library in common.manifest_libraries(manifest) + sorted(common.FONTS) + ["README"]:
        if not (licences / ("%s.txt" % library)).is_file():
            problems.append("licenses/%s.txt is missing" % library)
    files = [path for path in folder.rglob("*") if path.is_file() or path.is_symlink()]
    names = {path.name for path in files if not path.is_symlink()}  # a file of its own, not a link
    for what, pattern in SHARED.items():
        if not any(re.match(pattern, name) for name in names):
            problems.append("no shared library file of %s" % what)
    for path in files:
        if common.NEVER_SHIPPED.search(path.name):
            problems.append("%s must not be shipped" % path.relative_to(folder))
    return problems


def foreign(path, folder):
    """Whether a file the app loaded comes from somewhere it must not: the build computer's home, vcpkg or a Qt
    installation, instead of the package or the system."""
    real = os.path.realpath(path)
    if common.inside(real, [folder]):
        return False
    if real.startswith(("/System/", "/usr/lib/")):
        return False
    return common.inside(real, [str(Path.home())]) or "vcpkg_installed" in real or "/Qt/" in real


def start(folder, which, version):
    """Runs the app with --version from the unpacked copy, in a folder of its own. Returns the problems."""
    system = SYSTEMS[which]
    program = folder / PROGRAMS[which]
    with tempfile.TemporaryDirectory(prefix="hackcad-run-") as elsewhere:
        result = subprocess.run([str(program), "--version"], cwd=elsewhere, env=system.run_environment(),
                                capture_output=True, text=True, timeout=60, check=False)
    problems = []
    if result.returncode != 0 or result.stdout.strip() != "HackCAD %s" % version:
        problems.append("--version printed %r (exit %d), not 'HackCAD %s'; %s" % (
            result.stdout.strip(), result.returncode, version, result.stderr.strip()[-2000:]))
    loaded = system.loaded(result.stderr)
    problems += ["the app loaded %s from outside the package" % path for path in loaded if foreign(path, folder)]
    return problems, loaded


def check(archive, version, start_app=True):
    """Unpacks and checks one archive; returns the problems and what was looked at."""
    archive = Path(archive)
    match = NAME.match(archive.name)
    if not match or match.group("label") not in SYSTEMS:
        return ["%s is not named HackCAD-<version>-<system>.zip or .tar.gz" % archive.name], {}
    which = match.group("label")
    if match.group("version") != version or common.ARCHIVES[which] != match.group("ext"):
        return ["%s is not the %s archive of version %s" % (archive.name, which, version)], {}
    manifest = json.loads((common.ROOT / "vcpkg.json").read_text(encoding="utf-8"))
    report = {"archive": archive.name, "bytes": archive.stat().st_size}
    with tempfile.TemporaryDirectory(prefix="hackcad-check-") as temporary:
        folder = common.unpack(archive, Path(temporary))
        problems = contents(folder, which, version, manifest)
        here = host_label()
        if which == "macos-arm64" and here == which:
            problems += macos.check(folder)
        if which == "linux-x64" and here == which:
            problems += linux.check(folder)
        if which == "windows-x64":
            problems += windows.check(folder)
        report["unpacked bytes"] = sum(path.stat().st_size for path in folder.rglob("*")
                                       if path.is_file() and not path.is_symlink())
        if start_app and here == which:
            found, loaded = start(folder, which, version)
            problems += found
            report["started"] = True
            report["libraries loaded"] = len(loaded)
        else:
            report["started"] = False
    return problems, report
