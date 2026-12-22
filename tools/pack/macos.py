"""The macOS package (R-APP-910): HackCAD.app with its libraries inside, an ad-hoc signature (C6), in a .zip. Where the
release workflow was given Apple's certificate (R-APP-018), a Developer ID signature with the hardened runtime instead,
and the app is notarised.

The app gets Contents/MacOS/HackCAD, Contents/Frameworks with Qt's frameworks and the libraries of vcpkg,
Contents/PlugIns with the Qt plugins it needs, and Contents/Resources/qt.conf that sends Qt there. Every path that
pointed into the build folder or the Qt installation is replaced by one relative to the file itself, and code for other
processors is removed from Qt's universal files. Only the tools of Xcode's command line tools: otool, lipo,
install_name_tool, codesign and ditto.
"""
import os
import plistlib
import re
import shutil
import tempfile
from pathlib import Path

from . import common, installers

SYSTEM = ("/System/", "/usr/lib/")
FRAMEWORK = re.compile(r"^(?P<bundle>.*/(?P<name>[^/]+)\.framework)/Versions/(?P<version>[^/]+)/(?P=name)$")
MAGIC = {b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe", b"\xca\xfe\xba\xbe", b"\xbe\xba\xfe\xca"}
# Where each kind of file finds the libraries in Contents/Frameworks.
RPATHS = {"executable": "@executable_path/../Frameworks", "plugin": "@loader_path/../../Frameworks",
          "library": "@loader_path", "framework": "@loader_path/../../.."}


def is_macho(path):
    """Whether a file is a Mach-O binary or a universal one (not a link)."""
    if path.is_symlink() or not path.is_file():
        return False
    with open(path, "rb") as file:
        return file.read(4) in MAGIC


def load_commands(path):
    """The libraries a file loads, its own name and its search paths, from otool."""
    listing = common.run(["otool", "-l", path])
    loads, rpaths, ident = [], [], None
    for block in listing.split("Load command ")[1:]:
        kind = re.search(r"cmd (\S+)", block)
        value = re.search(r"(?:name|path) (.+?) \(offset \d+\)", block)
        if not kind or not value:
            continue
        if kind.group(1) in ("LC_LOAD_DYLIB", "LC_LOAD_WEAK_DYLIB", "LC_REEXPORT_DYLIB", "LC_LAZY_LOAD_DYLIB"):
            loads.append(value.group(1))
        elif kind.group(1) == "LC_RPATH":
            rpaths.append(value.group(1))
        elif kind.group(1) == "LC_ID_DYLIB":
            ident = value.group(1)
    return loads, rpaths, ident


def minimum_system(path):
    """The oldest macOS a binary runs on (LC_BUILD_VERSION), for Info.plist."""
    match = re.search(r"cmd LC_BUILD_VERSION.*?minos (\S+)", common.run(["otool", "-l", path]), re.S)
    return match.group(1) if match else "13.0"


def info_plist(version, minimum):
    """Contents/Info.plist: what macOS needs to start the folder as an app, and the .hackcad files it opens."""
    return plistlib.dumps(installers.document_types() | {
        "CFBundleDevelopmentRegion": "en", "CFBundleExecutable": "HackCAD", "CFBundleIdentifier": "org.hackpgh.hackcad",
        "CFBundleInfoDictionaryVersion": "6.0", "CFBundleName": "HackCAD", "CFBundleDisplayName": "HackCAD",
        "CFBundlePackageType": "APPL", "CFBundleShortVersionString": version, "CFBundleVersion": version,
        "LSMinimumSystemVersion": minimum, "NSHighResolutionCapable": True, "NSPrincipalClass": "NSApplication",
        "NSSupportsAutomaticGraphicsSwitching": True})


def copy_framework(binary, frameworks):
    """Copies a framework (its binary, Info.plist and resources; no headers) and makes its usual links."""
    match = FRAMEWORK.match(binary)
    bundle, name, version = Path(match.group("bundle")), match.group("name"), match.group("version")
    target = frameworks / ("%s.framework" % name)
    versions = target / "Versions" / version
    common.copy_file(binary, versions / name)
    resources = bundle / "Versions" / version / "Resources"
    if resources.is_dir():
        shutil.copytree(resources, versions / "Resources", symlinks=False,
                        ignore=shutil.ignore_patterns("*.prl", "*.cmake", "*.dSYM"))
    (target / "Versions" / "Current").symlink_to(version)
    (target / name).symlink_to("Versions/Current/%s" % name)
    if (versions / "Resources").is_dir():
        (target / "Resources").symlink_to("Versions/Current/Resources")
    return versions / name


def thin(path, processor):
    """Removes the code for other processors from a universal file."""
    archs = common.run(["lipo", "-archs", path]).split()
    if len(archs) > 1:
        if processor not in archs:
            raise common.PackageError("%s has no code for %s (%s)" % (path, processor, " ".join(archs)))
        common.run(["lipo", "-thin", processor, "-output", path, path])


def relative_name(name):
    """@rpath/<…> for a library that was named by its path in the build folder or the Qt installation."""
    match = FRAMEWORK.match(name)
    if match:
        return "@rpath/%s.framework/Versions/%s/%s" % (match.group("name"), match.group("version"), match.group("name"))
    return "@rpath/%s" % Path(name).name


def relocate(path, kind):
    """Points a file's search paths and library names into the app instead of the build computer's folders."""
    loads, rpaths, ident = load_commands(path)
    changes = []
    for rpath in dict.fromkeys(rpaths):
        if not rpath.startswith("@"):
            changes += ["-delete_rpath", rpath]
    if RPATHS[kind] not in rpaths:
        changes += ["-add_rpath", RPATHS[kind]]
    for name in loads:
        if name.startswith("/") and not name.startswith(SYSTEM):
            changes += ["-change", name, relative_name(name)]
    if ident and ident.startswith("/"):
        changes += ["-id", relative_name(ident)]
    if changes:
        common.run(["install_name_tool"] + changes + [path])


MACOS_SECRETS = ["MACOS_CERTIFICATE_P12", "MACOS_CERTIFICATE_PASSWORD", "MACOS_SIGNING_IDENTITY"]
NOTARY_SECRETS = ["APPLE_ID", "APPLE_TEAM_ID", "APPLE_APP_PASSWORD"]


def signing_identity():
    """The Developer ID the workflow imported (HACKCAD_MACOS_IDENTITY), or None for an ad-hoc signature."""
    return os.environ.get("HACKCAD_MACOS_IDENTITY") or None


def sign_command(path, identity):
    """codesign of one file: ad-hoc without an identity (Apple silicon runs only signed code), else Developer ID with
    the hardened runtime and Apple's time stamp, as notarisation requires (R-APP-018 C1)."""
    if identity is None:
        return ["codesign", "--force", "--sign", "-", "--timestamp=none", path]
    return ["codesign", "--force", "--sign", identity, "--options", "runtime", "--timestamp", path]


def sign(path, identity=None):
    """Signs one file or bundle."""
    common.run(sign_command(path, identity))


def notarise(archive):
    """Sends the .zip to Apple's notary service, staples the ticket to the app and packs it again. Needs the
    Developer ID signature and the notary's secrets; without them the log says it was skipped."""
    credentials = [os.environ.get(name, "") for name in NOTARY_SECRETS]
    if signing_identity() is None or not all(credentials):
        installers.skipped("Notarising the macOS app", MACOS_SECRETS + NOTARY_SECRETS)
        return False
    apple_id, team, password = credentials
    common.run(["xcrun", "notarytool", "submit", archive, "--apple-id", apple_id, "--team-id", team,
                "--password", password, "--wait"])
    with tempfile.TemporaryDirectory(prefix="hackcad-notarise-") as temporary:
        folder = common.unpack(archive, Path(temporary))
        common.run(["xcrun", "stapler", "staple", folder / "HackCAD.app"])
        common.run(["xcrun", "stapler", "validate", folder / "HackCAD.app"])
        common.run(["spctl", "--assess", "--type", "execute", "--verbose", folder / "HackCAD.app"])
        Path(archive).unlink()
        pack(folder, archive)
    return True


def make(inputs, stage, out):
    """Lays out and signs HackCAD.app in <stage>/HackCAD-<version>-macos-arm64 and packs it into <out>."""
    version, which = inputs["version"], inputs["label"]
    folder = stage / common.folder_name(version, which)
    contents = folder / "HackCAD.app" / "Contents"
    frameworks, plugins = contents / "Frameworks", contents / "PlugIns"
    executable = common.copy_file(inputs["app"], contents / "MacOS" / "HackCAD")
    files = {executable: "executable"}
    sources = []
    for category, source in common.select_plugins(inputs["qt_plugins"], which):
        files[common.copy_file(source, plugins / category / source.name)] = "plugin"
        sources.append(source)

    found, missing = common.runtime_dependencies(inputs["cmake"], "macos", [inputs["app"]], sources,
                                                 [inputs["vcpkg"] + "/lib", inputs["qt_libs"]])
    if missing:
        raise common.PackageError("libraries that could not be found: %s" % ", ".join(missing))
    names = {source.name for source in sources}  # the Qt plugins, for the licence of Qt
    for library in common.shipped(found, [inputs["vcpkg"], inputs["qt_prefix"]]):
        if FRAMEWORK.match(library):
            files[copy_framework(library, frameworks)] = "framework"
            names.add(FRAMEWORK.match(library).group("name") + ".framework")
        else:
            files[common.copy_file(library, frameworks / Path(library).name)] = "library"
            names.add(Path(library).name)

    (contents / "Info.plist").write_bytes(info_plist(version, minimum_system(executable)))
    (contents / "Resources").mkdir(parents=True, exist_ok=True)
    (contents / "Resources" / "qt.conf").write_text(common.qt_conf("", "PlugIns"), encoding="utf-8")
    (contents / "PkgInfo").write_text("APPL????", encoding="ascii")

    for path, kind in files.items():
        thin(path, inputs["processor"])
        relocate(path, kind)
    identity = signing_identity()
    if identity is None:
        installers.skipped("The Developer ID signature (an ad-hoc one is made)", MACOS_SECRETS)
    for path, kind in files.items():  # inside out: the app's signature covers those of its parts
        if kind != "executable":
            sign(path.parents[2] if kind == "framework" else path, identity)
    sign(folder / "HackCAD.app", identity)
    return folder, names


def pack(folder, archive):
    """A .zip that keeps the frameworks' links and the signatures, as the Finder makes it."""
    common.run(["ditto", "-c", "-k", "--keepParent", folder, archive])


def resolves(path, name, rpaths, app_rpaths):
    """Whether the library a file loads under @rpath, @loader_path or @executable_path is in the app."""
    executable = path
    while executable.name != "Contents":
        executable = executable.parent
    executable = executable / "MacOS" / "HackCAD"

    def expand(value):
        value = value.replace("@loader_path", str(path.parent)).replace("@executable_path", str(executable.parent))
        return Path(os.path.normpath(value))

    if name.startswith("@rpath/"):
        return any(expand(rpath + name[6:]).exists() for rpath in rpaths + app_rpaths)
    return expand(name).exists()


def check(folder):
    """What only a Mac can tell of the package: no path into the build computer's folders, every library found
    inside the app, and a signature that codesign accepts (C6). Returns the problems."""
    problems = []
    app = folder / "HackCAD.app"
    executable = app / "Contents" / "MacOS" / "HackCAD"
    if not executable.is_file():
        return ["HackCAD.app/Contents/MacOS/HackCAD is missing"]
    app_rpaths = load_commands(executable)[1]
    for path in sorted(app.rglob("*")):
        if not is_macho(path):
            continue
        loads, rpaths, ident = load_commands(path)
        where = path.relative_to(folder)
        for value in loads + rpaths + ([ident] if ident else []):
            if value.startswith("/") and not value.startswith(SYSTEM):
                problems.append("%s names %s, outside the app and the system" % (where, value))
        for name in loads:
            if name.startswith("@") and not resolves(path, name, rpaths, app_rpaths):
                problems.append("%s loads %s, which is not in the app" % (where, name))
    result = common.subprocess.run(["codesign", "--verify", "--deep", "--strict", str(app)], capture_output=True,
                                   text=True, check=False)
    if result.returncode != 0:
        problems.append("codesign --verify refuses the app: %s" % result.stderr.strip())
    return problems


def run_environment():
    """The environment of a trial run: dyld names every library it loads, and nothing points it elsewhere."""
    environment = {name: value for name, value in os.environ.items() if not name.startswith(("DYLD_", "QT_"))}
    environment["DYLD_PRINT_LIBRARIES"] = "1"
    return environment


def loaded(stderr):
    """The files dyld says it loaded, from lines such as `dyld[123]: <UUID> /path` (the UUID since macOS 12)."""
    return [match.group(1) for match in re.finditer(r"(?m)^dyld\[\d+\]: (?:<[0-9A-F-]+> )?(/.*)$", stderr)]
