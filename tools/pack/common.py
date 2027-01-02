"""What every package shares (R-APP-910): the version of a tag, the names of the archives, the libraries to ship, the
Qt plugins, the archives themselves and the list of their SHA-256 hashes.

Only the standard library: the release builds run this on GitHub's computers with their own Python.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
import tarfile
import tempfile
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]

# The fonts inside the program, each with its licence text, which goes into every package (docs/dependencies.md, Inter).
FONTS = {"inter": ROOT / "data" / "fonts" / "Inter-LICENSE.txt"}

# C1, C9: only a tag v<major>.<minor>.<patch>. The workflow's filter says the same in GitHub's patterns
# (tests/buildsystem/test_release.py compares the two).
TAG = re.compile(r"^v(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$")

# The archive of each system (C2), by the system and processor CMake built for.
LABELS = {("Darwin", "arm64"): "macos-arm64", ("Linux", "x64"): "linux-x64", ("Windows", "x64"): "windows-x64"}
ARCHIVES = {"macos-arm64": ".zip", "linux-x64": ".tar.gz", "windows-x64": ".zip"}
PROCESSORS = {"arm64": "arm64", "aarch64": "arm64", "x86_64": "x64", "amd64": "x64", "x64": "x64"}

# Never in a package: the test library, and Microsoft's shader compiler that Dawn's port brings on Windows, whose
# terms we cannot pass on and which the renderer does not use (docs/dependencies.md, dawn).
NEVER_SHIPPED = re.compile(r"(^|[/\\])(lib)?(gtest|gmock)[^/\\]*$|(^|[/\\])(dxcompiler|dxil)\.dll$", re.I)

# The Qt plugins each system needs, by folder; "*" takes all of a folder. The app draws its widgets itself and its 3D
# view with Dawn, opens photos with the PNG reader inside Qt or with the system (docs/dependencies.md, Photos), and
# asks for the system's TLS by name (src/shell/github_sink.cpp).
PLUGINS = {
    "macos-arm64": {"platforms": ["qcocoa"], "styles": ["qmacstyle"], "tls": ["qsecuretransportbackend"]},
    "linux-x64": {"platforms": ["qxcb"], "platforminputcontexts": ["*"], "tls": ["qopensslbackend"]},
    "windows-x64": {"platforms": ["qwindows"], "styles": ["*"], "tls": ["qschannelbackend"]},
}

# Manifest features whose libraries are not shipped: they build the tests.
TEST_FEATURES = {"tests"}


class PackageError(Exception):
    """A package that cannot be made or does not pass its check."""


def tag_version(tag):
    """The version of a release tag and whether it is a pre-release (below 1.0.0); ValueError for any other tag."""
    match = TAG.match(tag)
    if not match:
        raise ValueError("not a release tag: %r (want v<major>.<minor>.<patch>, such as v0.1.0)" % tag)
    return "%s.%s.%s" % match.groups(), match.group(1) == "0"


def label(system, processor):
    """The system and processor of an archive's name, such as macos-arm64."""
    key = (system, PROCESSORS.get(processor.lower(), processor))
    if key not in LABELS:
        raise PackageError("no package is made for %s on %s" % key)
    return LABELS[key]


def archive_name(version, which):
    """HackCAD-<version>-<system>.<zip or tar.gz> (C2)."""
    return "HackCAD-%s-%s%s" % (version, which, ARCHIVES[which])


def folder_name(version, which):
    """The one folder each archive unpacks to."""
    return "HackCAD-%s-%s" % (version, which)


def load_inputs(build):
    """What CMake wrote about the build (cmake/HackCADPackage.cmake)."""
    path = Path(build) / "package_inputs.json"
    if not path.is_file():
        raise PackageError("%s is missing: configure with HACKCAD_BUILD_SHELL=ON first" % path)
    inputs = json.loads(path.read_text(encoding="utf-8"))
    inputs["label"] = label(inputs["system"], inputs["processor"])
    return inputs


def manifest_libraries(manifest):
    """The libraries vcpkg.json names, except those that only build the tests: each needs a licence file (TC-2)."""
    def names(entries):
        return [entry if isinstance(entry, str) else entry["name"] for entry in entries]

    libraries = names(manifest.get("dependencies", []))
    for feature, body in sorted(manifest.get("features", {}).items()):
        if feature not in TEST_FEATURES:
            libraries += names(body.get("dependencies", []))
    return sorted(set(libraries))


def run(command, **options):
    """Runs a tool, and fails with its output when it fails."""
    result = subprocess.run([str(part) for part in command], capture_output=True, text=True, check=False, **options)
    if result.returncode != 0:
        raise PackageError("%s failed (%d):\n%s%s" % (" ".join(map(str, command)), result.returncode,
                                                     result.stdout, result.stderr))
    return result.stdout


def cmake_list(paths):
    """A CMake list of paths that may hold spaces or semicolons."""
    return " ".join("[==[%s]==]" % Path(path).as_posix() for path in paths)


def runtime_dependencies(cmake, platform, executables, modules, directories):
    """The libraries that the executables and modules load, as CMake's file(GET_RUNTIME_DEPENDENCIES) resolves them,
    and the names it could not resolve."""
    with tempfile.TemporaryDirectory(prefix="hackcad-deps-") as temporary:
        script = Path(temporary) / "input.cmake"
        output = Path(temporary) / "found.txt"
        script.write_text("set(PLATFORM %s)\nset(EXECUTABLES %s)\nset(MODULES %s)\nset(DIRECTORIES %s)\n"
                          "set(OUTPUT [==[%s]==])\n" % (platform, cmake_list(executables), cmake_list(modules),
                                                        cmake_list(directories), output.as_posix()),
                          encoding="utf-8")
        run([cmake, "-DINPUT=%s" % script.as_posix(), "-P", HERE / "dependencies.cmake"])
        lines = output.read_text(encoding="utf-8").splitlines()
    found = [os.path.normpath(line[6:]) for line in lines if line.startswith("found ")]
    missing = [line[8:] for line in lines if line.startswith("missing ")]
    return found, missing


def inside(path, roots):
    """Whether a file lies under one of the folders, after following links."""
    real = os.path.normcase(os.path.realpath(path))
    for root in roots:
        top = os.path.normcase(os.path.realpath(root))
        if real == top or real.startswith(top.rstrip(os.sep) + os.sep):
            return True
    return False


def shipped(found, roots):
    """Of the resolved libraries, those that come from vcpkg or Qt; the system's own stay with the system."""
    return sorted({path for path in found if inside(path, roots) and not NEVER_SHIPPED.search(path)})


def plugin_stem(path):
    """qcocoa for libqcocoa.dylib, qwindows for qwindows.dll, qxcb for libqxcb.so."""
    name = Path(path).name.split(".")[0]
    return name[3:] if name.startswith("lib") else name


def select_plugins(plugins, which):
    """The Qt plugins of PLUGINS that this Qt has, as (folder, file); a named one that is missing is an error."""
    chosen = []
    for folder, wanted in sorted(PLUGINS[which].items()):
        files = sorted(path for path in (Path(plugins) / folder).glob("*")
                       if path.is_file() and not path.name.endswith((".dSYM", ".debug", ".pdb", ".prl")))
        stems = {plugin_stem(path): path for path in files}
        if wanted == ["*"]:
            chosen += [(folder, path) for path in files]
            continue
        for stem in wanted:
            if stem not in stems:
                raise PackageError("the Qt plugin %s/%s is missing from %s" % (folder, stem, plugins))
            chosen.append((folder, stems[stem]))
    return chosen


def copy_file(source, target):
    """Copies the contents of a file (through any link) and keeps it executable."""
    target = Path(target)
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, target)
    target.chmod(0o755)
    return target


def qt_conf(prefix, plugins):
    """qt.conf: where Qt finds its plugins in the package, instead of the folder it was built in."""
    lines = ["[Paths]"]
    if prefix:
        lines.append("Prefix = %s" % prefix)
    lines.append("Plugins = %s" % plugins)
    return "\n".join(lines) + "\n"


def write_text(path, text, newline="\n"):
    """Writes a text file with the given line ends (Path.write_text takes them only from Python 3.10)."""
    with open(path, "w", encoding="utf-8", newline=newline) as file:
        file.write(text)


def install_text(which, version):
    """INSTALL.txt of a system (C4), from tools/pack/install-<system>.txt."""
    text = (HERE / ("install-%s.txt" % which.split("-")[0])).read_text(encoding="utf-8")
    return text.replace("{version}", version)


def sha256(path):
    """The SHA-256 of a file, in hex."""
    digest = hashlib.sha256()
    with open(path, "rb") as file:
        for block in iter(lambda: file.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def sums(paths):
    """SHA256SUMS (C2): one line per file, as sha256sum writes it, so that `sha256sum -c SHA256SUMS` checks them."""
    return "".join("%s  %s\n" % (sha256(path), Path(path).name) for path in sorted(paths, key=lambda p: Path(p).name))


def write_tar(folder, archive):
    """A .tar.gz of one folder, with links kept as links."""
    with tarfile.open(archive, "w:gz") as tar:
        tar.add(folder, arcname=Path(folder).name)


def write_zip(folder, archive):
    """A .zip of one folder (Windows: no links to keep)."""
    folder = Path(folder)
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as file:
        for path in sorted(folder.rglob("*")):
            if path.is_file():
                file.write(path, path.relative_to(folder.parent).as_posix())


def unpack(archive, target):
    """Unpacks an archive into an empty folder and returns the one folder it holds."""
    archive, target = Path(archive), Path(target)
    if archive.name.endswith(".tar.gz"):
        with tarfile.open(archive) as tar:
            if hasattr(tarfile, "tar_filter"):  # Python 3.12, and later fixes of older ones: no paths out of target
                tar.extractall(target, filter="tar")
            else:
                tar.extractall(target)  # our own archive, just made
    elif shutil.which("ditto") and "-macos-" in archive.name:
        run(["ditto", "-x", "-k", archive, target])  # keeps the links of frameworks and the signatures
    else:
        with zipfile.ZipFile(archive) as file:
            file.extractall(target)
    folders = [path for path in target.iterdir() if path.is_dir() and not path.name.startswith("__MACOSX")]
    if len(folders) != 1:
        raise PackageError("%s holds %d folders, not one" % (archive.name, len(folders)))
    return folders[0]
