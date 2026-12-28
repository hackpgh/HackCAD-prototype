"""The licence texts of a package (R-APP-910 C4, C8): one file per library that vcpkg built for the app, with where to get
its source, the files of it the package holds, and a README with what the LGPL libraries' licences ask of us.

vcpkg keeps the licence text of each port in share/<port>/copyright and its origin in share/<port>/vcpkg.spdx.json. A Qt
installed from qt.io has neither; its licence texts are in the installation's Licenses folder and its bill of materials
in sbom/.
"""
import json
import re
from pathlib import Path

from .common import FONTS, PackageError, manifest_libraries, write_text

# vcpkg ports that are tools of the build or of the tests, not libraries of the app.
NOT_SHIPPED_PORTS = re.compile(r"^(vcpkg-.*|pkgconf|pkgconfig|gtest)$")
VCPKG_RECIPES = "git+https://github.com/Microsoft/vcpkg"
REPOSITORY = "https://github.com/hackpgh/HackCAD-prototype"


def source_of(location):
    """A download location of an SBOM as a place to get the source: a repository at a tag or commit, or a file."""
    match = re.match(r"^git\+(https://[^@]+?)(?:\.git)?@(.+)$", location)
    if match:
        return "%s (at %s)" % match.groups()
    match = re.match(r"^https://raw\.githubusercontent\.com/([^/]+)/([^/]+)/([0-9a-f]{40})/", location)
    if match:
        return "https://github.com/%s/%s (at %s)" % match.groups()
    return location


def port_record(share):
    """Name, version, licence, home page, sources and recipe of a vcpkg port, from its vcpkg.spdx.json."""
    spdx = json.loads((share / "vcpkg.spdx.json").read_text(encoding="utf-8"))
    packages = spdx["packages"]
    port = packages[0]
    sources = []
    for package in packages[1:]:
        location = package.get("downloadLocation", "NONE")
        if location in ("NONE", "NOASSERTION") or location.startswith(VCPKG_RECIPES):
            continue
        source = source_of(location)
        if source not in sources:
            sources.append(source)
    recipe = port.get("downloadLocation", "")
    return {"name": port["name"], "version": port.get("versionInfo", ""), "licence": port.get("licenseConcluded", ""),
            "home": port.get("homepage", ""), "sources": sources,
            "recipe": source_of(recipe) if recipe.startswith(VCPKG_RECIPES) else ""}


def port_files(installed, port):
    """The file names a port installed (vcpkg/info/<port>_<version>_<triplet>.list)."""
    info = installed.parent / "vcpkg" / "info"
    names = set()
    for listing in info.glob("%s_*.list" % port):
        if listing.name.split("_")[0] == port:
            names |= {Path(line.strip()).name for line in listing.read_text(encoding="utf-8").splitlines()}
    return names


def header(record, files):
    """The lines above a licence text: what the library is and where its source is."""
    lines = ["%s %s" % (record["name"], record["version"]), "",
             "Licence: %s" % (record["licence"] or "see below")]
    if record["home"]:
        lines.append("Home page: %s" % record["home"])
    for source in record["sources"]:
        lines.append("Source: %s" % source)
    if record["recipe"]:
        lines.append("Built with the vcpkg recipe at %s" % record["recipe"])
    if record.get("patched"):
        lines.append(record["patched"])
    if files:
        lines.append("In this package: %s" % ", ".join(sorted(files)))
    else:
        lines.append("In this package: no file of its own; it is compiled into the app or the libraries that use it")
    return "\n".join(lines) + "\n\n" + "-" * 78 + "\n\n"


def vcpkg_licences(installed, shipped_names):
    """(port, text) for each port vcpkg installed for the app that has a licence text."""
    texts = []
    share = installed / "share"
    for folder in sorted(path for path in share.iterdir() if path.is_dir()):
        if NOT_SHIPPED_PORTS.match(folder.name) or not (folder / "copyright").is_file():
            continue
        if not (folder / "vcpkg.spdx.json").is_file():
            continue
        record = port_record(folder)
        if record["name"] == "planegcs":
            record["patched"] = ("Built by the overlay port ports/planegcs of HackCAD (%s), which says in the text "
                                 "below what it changes" % REPOSITORY)
        files = port_files(installed, folder.name) & shipped_names
        texts.append((folder.name, header(record, files) +
                      (folder / "copyright").read_text(encoding="utf-8", errors="replace")))
    return texts


def qt_folder(prefix, name):
    """A folder of a Qt installed from qt.io: <root>/<version>/<system>/ is the prefix, <root>/<name> beside it."""
    for candidate in (prefix / name, prefix.parent.parent / name):
        if candidate.is_dir():
            return candidate
    return None


def installed_qt_licences(prefix, version, shipped_names):
    """qtbase.txt and qtbase-third-party.txt for a Qt installed from qt.io (not built by vcpkg)."""
    licences = qt_folder(prefix, "Licenses")
    if licences is None or not (licences / "LICENSE").is_file():
        raise PackageError("no licence texts of Qt next to %s" % prefix)
    sbom = prefix / "sbom" / ("qtbase-%s.spdx.json" % version)
    origin = ""
    bundled = []
    if sbom.is_file():
        spdx = json.loads(sbom.read_text(encoding="utf-8"))
        for package in spdx["packages"]:
            if package["name"] == "qtbase":
                origin = source_of(package.get("downloadLocation", "").replace("git://", "git+https://"))
            elif "Bundled" in package["name"] or "Attribution" in package["name"]:
                bundled.append(package)
    minor = ".".join(version.split(".")[:2])
    record = {"name": "qtbase", "version": version, "licence": "LGPL-3.0-only (Qt also offers GPL-3.0 and a "
              "commercial licence; HackCAD uses Qt under the LGPL)", "home": "https://www.qt.io",
              "sources": ["https://download.qt.io/official_releases/qt/%s/%s/submodules/" % (minor, version)] +
              ([origin] if origin else []), "recipe": ""}
    qt_files = {name for name in shipped_names if name.startswith(("Qt", "libQt", "libq", "q"))}
    text = header(record, qt_files) + (licences / "LICENSE").read_text(encoding="utf-8", errors="replace")
    exception = licences / "LICENSE.GPL3-EXCEPT"
    if exception.is_file():
        text += "\n\n" + exception.read_text(encoding="utf-8", errors="replace")
    texts = [("qtbase", text)]
    if bundled:
        lines = ["Code of other projects inside Qt's own files (from Qt's bill of materials, %s)" % sbom.name, ""]
        for package in bundled:
            lines += ["%s %s" % (package["name"], package.get("versionInfo", "")),
                      "  Licence: %s" % package.get("licenseConcluded", ""),
                      "  Source: %s" % source_of(package.get("downloadLocation", "")),
                      "  " + str(package.get("copyrightText", "")).replace("\n", "\n  "), ""]
        extracted = spdx.get("hasExtractedLicensingInfos", [])
        if extracted:
            lines += ["", "Licences named above that are not in the SPDX list:", ""]
            for info in extracted:
                lines += [info.get("licenseId", ""), info.get("extractedText", ""), ""]
        texts.append(("qtbase-third-party", "\n".join(lines) + "\n"))
    return texts


def readme(version, qt_version, manifest, shipped_names):
    """licenses/README.txt: HackCAD's own licence, which libraries are LGPL and how to replace them."""
    def files(pattern):
        return ", ".join(sorted(name for name in shipped_names if re.search(pattern, name))) or "-"

    return """HackCAD {version}: licences

HackCAD's own code is under the {own} licence, as its manifest (vcpkg.json) declares; its source is at
{repository}.

Each file in this folder holds the licence of one library or font in this package, and says where to get its
source and which files of the package it is.

Three libraries are under the GNU Lesser General Public License. Each is a separate shared library in
this package, loaded when HackCAD starts, so that you may replace it with your own build of the same
version, built from the source named in its file:

- Qt {qt} (LGPL-3.0): {qt_files}
- Open CASCADE Technology (LGPL-2.1 with the Open CASCADE exception): {occt_files}
- PlaneGCS, the sketch solver of FreeCAD (LGPL-2.1 or later): {gcs_files}

HackCAD uses Open CASCADE Technology, a software development platform of Open Cascade SAS
(https://dev.opencascade.org).

On macOS the libraries are inside HackCAD.app/Contents/Frameworks. After replacing one, sign the app
again so that macOS starts it:  codesign --force --deep --sign - HackCAD.app
""".format(version=version, own=manifest.get("license", "not declared"), repository=REPOSITORY,
           qt=qt_version, qt_files=files(r"(^|lib)Qt6?\w*|^Qt\w+$|\.framework"),
           occt_files=files(r"^(lib)?TK\w+"), gcs_files=files(r"planegcs"))


def write_licences(target, inputs, manifest, shipped_names):
    """Writes licenses/<library>.txt and licenses/README.txt; fails when a manifest library has no licence file."""
    target.mkdir(parents=True, exist_ok=True)
    texts = vcpkg_licences(Path(inputs["vcpkg"]), shipped_names)
    if "qtbase" not in {name for name, _ in texts} and inputs.get("qt_prefix"):
        texts += installed_qt_licences(Path(inputs["qt_prefix"]), inputs["qt_version"], shipped_names)
    missing = sorted(set(manifest_libraries(manifest)) - {name for name, _ in texts})
    if missing:
        raise PackageError("no licence text of %s" % ", ".join(missing))
    texts += [(name, path.read_text(encoding="utf-8")) for name, path in FONTS.items()]
    for name, text in texts:
        write_text(target / ("%s.txt" % name), text)
    write_text(target / "README.txt", readme(inputs["version"], inputs.get("qt_version", "6"), manifest, shipped_names))
    return sorted(name for name, _ in texts)
