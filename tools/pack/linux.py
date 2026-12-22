"""The Linux package (R-APP-910): a folder with a start script, the app in bin/, the libraries of vcpkg in lib/ and the Qt
plugins in plugins/, in a .tar.gz.

The script HackCAD puts lib/ first on the library path and starts bin/HackCAD; the libraries of the system (the C
library, X11, the Vulkan loader, fonts) stay those of the system. Search paths into the build folder are removed from
the files, so that nothing is looked for there. Not yet run on a Linux computer by the one who wrote it: the release
build on GitHub is its first test.
"""
import os
import re
import tempfile
from pathlib import Path

from . import common

LAUNCHER = """#!/bin/sh
# Starts HackCAD with the libraries of this folder (R-APP-910). The system's own libraries stay the system's.
here=$(dirname "$(readlink -f "$0")")
LD_LIBRARY_PATH="$here/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$here/bin/HackCAD" "$@"
"""


def search_paths(path):
    """The RPATH and RUNPATH of an ELF file, from objdump."""
    listing = common.run(["objdump", "-p", path])
    return [entry for match in re.finditer(r"^\s*(?:RPATH|RUNPATH)\s+(\S+)", listing, re.M)
            for entry in match.group(1).split(":")]


def clear_search_paths(cmake, paths):
    """Removes RPATH and RUNPATH from files that name a folder of the build computer; the start script finds lib/."""
    absolute = [path for path in paths if any(not entry.startswith("$ORIGIN") for entry in search_paths(path))]
    if not absolute:
        return
    with tempfile.TemporaryDirectory(prefix="hackcad-rpath-") as temporary:
        script = Path(temporary) / "rpath.cmake"
        script.write_text("".join("file(RPATH_REMOVE FILE [==[%s]==])\n" % Path(path).as_posix() for path in absolute),
                          encoding="utf-8")
        common.run([cmake, "-P", script])


def make(inputs, stage, out):
    """Lays out <stage>/HackCAD-<version>-linux-x64."""
    version, which = inputs["version"], inputs["label"]
    folder = stage / common.folder_name(version, which)
    executable = common.copy_file(inputs["app"], folder / "bin" / "HackCAD")
    files = [executable]
    sources = []
    for category, source in common.select_plugins(inputs["qt_plugins"], which):
        files.append(common.copy_file(source, folder / "plugins" / category / source.name))
        sources.append(source)
    found, missing = common.runtime_dependencies(inputs["cmake"], "linux", [inputs["app"]], sources,
                                                 [inputs["vcpkg"] + "/lib", inputs["qt_libs"]])
    ours = [name for name in missing if re.match(r"^lib(Qt6|TK|planegcs|webgpu_dawn)", name)]
    if ours:
        raise common.PackageError("libraries that could not be found: %s" % ", ".join(ours))
    names = {source.name for source in sources}  # the Qt plugins, for the licence of Qt
    for library in common.shipped(found, [inputs["vcpkg"], inputs["qt_prefix"]]):
        files.append(common.copy_file(library, folder / "lib" / Path(library).name))  # by the name it is loaded by
        names.add(Path(library).name)
    clear_search_paths(inputs["cmake"], files)
    common.write_text(folder / "bin" / "qt.conf", common.qt_conf("..", "plugins"))
    launcher = folder / "HackCAD"
    common.write_text(launcher, LAUNCHER)
    launcher.chmod(0o755)
    return folder, names


def pack(folder, archive):
    """A .tar.gz, which keeps the files executable."""
    common.write_tar(folder, archive)


def check(folder):
    """What a Linux computer can tell of the package: no search path into the build computer's folders."""
    problems = []
    if not (folder / "HackCAD").is_file() or not (folder / "bin" / "HackCAD").is_file():
        return ["the start script HackCAD or bin/HackCAD is missing"]
    for path in sorted([folder / "bin" / "HackCAD"] + list((folder / "lib").glob("*.so*")) +
                       list((folder / "plugins").rglob("*.so"))):
        for entry in search_paths(path):
            if not entry.startswith("$ORIGIN"):
                problems.append("%s searches %s" % (path.relative_to(folder), entry))
    return problems


def run_environment():
    """The environment of a trial run: the loader names each library it starts."""
    environment = {name: value for name, value in os.environ.items() if name not in ("LD_LIBRARY_PATH", "LD_PRELOAD")}
    environment["LD_DEBUG"] = "libs"
    return environment


def loaded(stderr):
    """The files the loader says it started."""
    return re.findall(r"calling init: (\S+)", stderr)
