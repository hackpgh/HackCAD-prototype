"""The Windows package (R-APP-910): HackCAD.exe with the DLLs of vcpkg and Microsoft's C++ runtime beside it and the Qt
plugins in plugins\\, in a .zip.

Windows looks for a DLL first in the folder of the program, so nothing has to be installed. The C++ runtime comes from
Visual Studio's folder of redistributable files (VCToolsRedistDir, set by tools/ci/msvc_environment.py on GitHub), so
that a computer without Visual Studio's runtime starts the app too (C3). Microsoft's shader compiler, which Dawn's port
brings, is left out (docs/dependencies.md, dawn). Not yet run on a Windows computer by the one who wrote it: the release
build on GitHub is its first test.
"""
import os
from pathlib import Path

from . import common


def runtime_files():
    """The DLLs of Microsoft's C++ runtime that may be shipped with a program."""
    folder = os.environ.get("VCToolsRedistDir")
    if not folder:
        raise common.PackageError("VCToolsRedistDir is not set: make the package in a Visual Studio prompt")
    found = sorted(Path(folder).glob("x64/Microsoft.VC*.CRT/*.dll"))
    if not found:
        raise common.PackageError("no C++ runtime under %s" % folder)
    return found


def make(inputs, stage, out):
    """Lays out <stage>/HackCAD-<version>-windows-x64."""
    version, which = inputs["version"], inputs["label"]
    folder = stage / common.folder_name(version, which)
    common.copy_file(inputs["app"], folder / "HackCAD.exe")
    sources = []
    for category, source in common.select_plugins(inputs["qt_plugins"], which):
        common.copy_file(source, folder / "plugins" / category / source.name)
        sources.append(source)
    found, _ = common.runtime_dependencies(inputs["cmake"], "windows", [inputs["app"]], sources,
                                           [inputs["vcpkg"] + "/bin", inputs["qt_bins"]])
    names = {source.name for source in sources}  # the Qt plugins, for the licence of Qt
    for library in common.shipped(found, [inputs["vcpkg"], inputs["qt_prefix"]]) + runtime_files():
        common.copy_file(library, folder / Path(library).name)
        names.add(Path(library).name)
    (folder / "qt.conf").write_text(common.qt_conf("", "plugins"), encoding="utf-8")
    return folder, names


def pack(folder, archive):
    """A .zip, which Windows' Explorer unpacks itself."""
    common.write_zip(folder, archive)


def check(folder):
    """The program is there; what Windows loads is seen only by starting it."""
    return [] if (folder / "HackCAD.exe").is_file() else ["HackCAD.exe is missing"]


def run_environment():
    """The environment of a trial run."""
    return dict(os.environ)


def loaded(_stderr):
    """Windows does not say which DLLs it loaded."""
    return []
