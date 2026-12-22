#!/usr/bin/env python3
"""Release packages of the desktop app (R-APP-910). The release workflow (.github/workflows/release.yml) runs exactly
these commands, and so can anyone on their own computer:

    python3 tools/package.py version v0.1.0                 the version of a tag, or an error for any other tag
    python3 tools/package.py make build/mac-arm64           HackCAD-<version>-<system>.<zip|tar.gz> in build/<preset>/package
    python3 tools/package.py check <archive> --version 0.1.0   unpacks it elsewhere and checks it (TC-2)
    python3 tools/package.py installer <archive> --out dist  the Windows setup.exe or the Linux .deb of a package
    python3 tools/package.py notarise <archive>             notarises the macOS app, where Apple's secrets are set
    python3 tools/package.py winget <setup.exe> --url <URL> --out <folder>   the manifests winget reads
    python3 tools/package.py sums <folder>                  writes <folder>/SHA256SUMS for every file in it

A package holds the app, its libraries as separate shared files, the Qt plugins it needs, the licence texts with
where to get each library's source, and INSTALL.txt. The libraries are those that CMake's file(GET_RUNTIME_DEPENDENCIES)
finds the app loading from vcpkg or Qt; the system's own stay with the system.
"""
import argparse
import json
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True
from pack import check, common, installers, licences, linux, macos, windows  # noqa: E402  (tools/pack)

SYSTEMS = {"macos-arm64": macos, "linux-x64": linux, "windows-x64": windows}


def make(build, out):
    """Makes the package of a build and returns the archive."""
    inputs = common.load_inputs(build)
    which = inputs["label"]
    if which != check.host_label():
        raise common.PackageError("a %s package is made on %s itself" % (which, which))
    system = SYSTEMS[which]
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    archive = out / common.archive_name(inputs["version"], which)
    with tempfile.TemporaryDirectory(prefix="hackcad-package-", dir=out) as temporary:
        folder, names = system.make(inputs, Path(temporary), out)
        common.write_text(folder / "INSTALL.txt", common.install_text(which, inputs["version"]),
                          "\r\n" if which.startswith("windows") else "\n")
        manifest = json.loads((common.ROOT / "vcpkg.json").read_text(encoding="utf-8"))
        licences.write_licences(folder / "licenses", inputs, manifest, names)
        if archive.exists():
            archive.unlink()
        system.pack(folder, archive)
    return archive


def main(arguments=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    commands = parser.add_subparsers(dest="command", required=True)
    version = commands.add_parser("version", help="the version of a release tag")
    version.add_argument("tag")
    made = commands.add_parser("make", help="make the package of a build")
    made.add_argument("build", help="the build folder, such as build/mac-arm64")
    made.add_argument("--out", help="where the archive goes (default: <build>/package)")
    checked = commands.add_parser("check", help="unpack an archive elsewhere and check it")
    checked.add_argument("archive")
    checked.add_argument("--version", required=True)
    checked.add_argument("--no-start", action="store_true", help="do not start the app")
    installed = commands.add_parser("installer", help="make the installer of a Windows or Linux package")
    installed.add_argument("archive")
    installed.add_argument("--out", required=True)
    notarised = commands.add_parser("notarise", help="notarise the app of a macOS package (Apple's secrets needed)")
    notarised.add_argument("archive")
    winget = commands.add_parser("winget", help="write the winget manifests of a Windows installer")
    winget.add_argument("setup")
    winget.add_argument("--url", required=True, help="where the release offers the installer")
    winget.add_argument("--out", required=True)
    summed = commands.add_parser("sums", help="write SHA256SUMS for every file of a folder")
    summed.add_argument("folder")
    options = parser.parse_args(arguments)

    try:
        if options.command == "version":
            number, prerelease = common.tag_version(options.tag)
            print("version=%s\nprerelease=%s" % (number, "true" if prerelease else "false"))
        elif options.command == "make":
            archive = make(options.build, options.out or Path(options.build) / "package")
            print(archive)
        elif options.command == "check":
            problems, report = check.check(options.archive, options.version, not options.no_start)
            for key, value in report.items():
                print("%s: %s" % (key, value))
            for problem in problems:
                print("PROBLEM: %s" % problem)
            return 1 if problems else 0
        elif options.command == "installer":
            print(installers.installer(options.archive, options.out))
        elif options.command == "notarise":
            macos.notarise(options.archive)
        elif options.command == "winget":
            setup = Path(options.setup)
            version = setup.name.split("-")[1]
            out = Path(options.out)
            out.mkdir(parents=True, exist_ok=True)
            for name, text in installers.winget_manifests(version, options.url, common.sha256(setup)).items():
                common.write_text(out / name, text)
                print(out / name)
        else:
            folder = Path(options.folder)  # R-APP-018 C7: every file the release offers
            files = sorted(path for path in folder.iterdir() if path.is_file() and path.name != "SHA256SUMS")
            if not files:
                raise common.PackageError("no files in %s" % folder)
            common.write_text(folder / "SHA256SUMS", common.sums(files))
            print((folder / "SHA256SUMS").read_text(encoding="utf-8"), end="")
    except ValueError as error:
        print(error, file=sys.stderr)
        return 2
    except common.PackageError as error:
        print("package: %s" % error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
