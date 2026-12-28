---
title: Release packages
---

# Release packages

How a version of HackCAD becomes the files that anyone can download, unpack or install, and start. It realizes A-BLD-1 and
implements R-APP-910 (decision ADR-5: early releases are unsigned zip and tar files with an install note) and, in part, R-APP-018 (installers, signing once certificates exist).

The packaging is one Python tool, `tools/package.py`. The release workflow on GitHub runs the same commands that
anyone can run on their own computer, so what GitHub does can be tried locally first.

## Making a package on your computer

After a build with a preset (see [Build and run](../index.md#build-and-run)):

```sh
python3 tools/package.py make build/mac-arm64                 # build/mac-arm64/package/HackCAD-<version>-macos-arm64.zip
python3 tools/package.py check build/mac-arm64/package/HackCAD-0.1.0-macos-arm64.zip --version 0.1.0
```

- `make` takes the build folder of a preset and writes `HackCAD-<version>-macos-arm64.zip`, `-linux-x64.tar.gz` or
  `-windows-x64.zip` into its folder `package` (another with `--out`). A package is made on its own system: a Mac makes the
  macOS one, and so on.
- `check` unpacks the archive into a temporary folder away from the build, and checks what TC-2 of R-APP-910 asks: `INSTALL.txt`
  with the version, `--version` printing it, Qt, Open CASCADE and the other LGPL libraries as separate files, a licence text for every library
  of `vcpkg.json` and of Qt, nothing that points into the build folder, vcpkg or a home folder, and on a Mac `codesign --verify --deep --strict`.
  It then starts the app from the unpacked copy for a few seconds with an empty home folder; on macOS and Linux it lists every library the app loads, and one
  from outside the package and the system fails the check (Windows does not say which it loaded). `--no-start` leaves that out.
- `sums <folder>` writes `SHA256SUMS` for the archives in a folder, in the form `shasum -a 256 -c` reads.
- `version <tag>` prints the version of a tag `v<major>.<minor>.<patch>` and fails for any other tag.

The version comes from CMake: `HACKCAD_VERSION` is the project's version unless it is given, as in
`cmake --preset mac-arm64 -DHACKCAD_VERSION=0.0.1`, and must have the form `1.2.3`. The app prints it with
`HackCAD --version` (`HackCAD 0.1.0`, without opening a window) and puts it in tester reports (`core::version()`, `report_details.cpp`).

## What is in a package

| System | Layout |
|---|---|
| macOS (Apple silicon) | `HackCAD-<version>/HackCAD.app` with the libraries in `Contents/Frameworks` (Qt as frameworks), the Qt plugins in `Contents/PlugIns`, `qt.conf`; every file signed ad hoc, then the app as a whole |
| Linux (x64) | `HackCAD-<version>/` with the program in `bin/`, the libraries in `lib/`, the Qt plugins in `plugins/`, and a launcher `HackCAD` that sets the library path |
| Windows (x64) | `HackCAD-<version>/` with `HackCAD.exe`, the libraries beside it, the Qt plugins in `plugins\`, `qt.conf`, and Visual C++'s runtime libraries from Visual Studio's redistributable folder |

Each package also has `INSTALL.txt` for its system (from `tools/pack/install-*.txt`; on Windows with Windows line endings)
and a folder `licenses` with one text per library, each starting with the library's licence, its version, where to get its
source and the files of the package that hold it, and a `README.txt` that explains the LGPL terms: the libraries under
the LGPL are separate files that can be replaced.

Which libraries go in: those that CMake's `file(GET_RUNTIME_DEPENDENCIES)` finds the app loading from vcpkg's or Qt's folders
(`tools/pack/dependencies.cmake`), and the Qt plugins for the platform, the style and secure connections. The system's own
libraries stay with the system. The build writes what the tool needs to know into `package_inputs.json` in the build folder
(`cmake/HackCADPackage.cmake`): the version, where Qt and vcpkg are, the system.

Licence texts come from vcpkg's `share/<port>/copyright` and its SPDX file (version and source location), and for Qt
from Qt's own licence folder and its SPDX bill of materials. A library of `vcpkg.json` without a text stops the package.
The font inside the program (Inter Bold, see [Decoration](decoration.md)) has its licence in `licenses/inter.txt`; the check of a package asks for it too.

## The release workflow

```mermaid
flowchart TD
  tag["Push of a tag v1.2.3"] --> version["version<br/><small>tools/package.py version</small>"]
  version -->|a version| build
  version -->|another tag| stop["Nothing more runs"]
  subgraph build["build: one for each system"]
    mac["mac-arm64"]
    linux["linux-x64"]
    win["win-x64"]
  end
  build -->|configure with the version, build, all tests,<br/>make, check| up["package-&lt;preset&gt; download"]
  up --> publish["publish<br/><small>only when all three passed</small>"]
  publish --> release["GitHub release with the three packages, two installers<br/>and SHA256SUMS, pre-release below 1.0.0"]
```

| File | What it does |
|---|---|
| `.github/workflows/release.yml` | The jobs `version`, `build` and `publish` (the interpreter of `build` and the permissions of `publish`: #321) |
| `tools/package.py`, `tools/pack/` | The tool: `common.py` (inputs, names, archives), `macos.py`, `linux.py`, `windows.py` (the layout of each system), `licences.py`, `check.py` |
| `cmake/HackCADPackage.cmake` | Writes `package_inputs.json` |
| `tests/buildsystem/test_release.py` | `build.release`: the tag filter, the order of the steps, the names, the checks of a package's contents and the licences, on any system |
| `tests/buildsystem/test_package.py` | `build.package`: makes and checks a real package of the build it belongs to; skipped where no package can be made |

- **Only tags of the form `v<major>.<minor>.<patch>`** start the workflow (C1, C9). GitHub's filter `v[0-9]+.[0-9]+.[0-9]+` already
  leaves out `v0.1.0-rc` and `v1.2`; the job `version` refuses what the filter lets through, such as `v01.0.0`, and then nothing else runs.
- **Nothing is published after a failure** (C7): `publish` needs all three builds, and each build stops at a failing test or check
  before its package is uploaded.
- **Pre-release below 1.0.0** (C2): `publish` collects the three packages, counts them, writes `SHA256SUMS` and creates the release
  with `gh release create --verify-tag`, marked as pre-release while the major version is 0.
- Only `publish` may write to the repository; the other jobs only read.
- **One interpreter name per runner** (#321). The Windows runner has `python` and no `python3`, so the job `build` sets `PYTHON` once
  (`python` on Windows, `python3` elsewhere, as `.github/actions/configure` does) and runs `"$PYTHON" tools/package.py make` and `check`;
  the jobs on Ubuntu, `version` and `publish`, say `python3`. `build.release` fails on a `build` job that names an interpreter in a step.
- **`actions: read` for `publish`** (#321): `gh run download` lists the artifacts of the run, which needs it besides `contents: write`.

The ordinary [automatic builds](ci.md) run on the tag's commit as well, as on every push.

## Installers and signatures (R-APP-018)

From the packages, `tools/package.py installer` makes `HackCAD-<version>-windows-x64-setup.exe` with Inno Setup and
`hackcad_<version>_amd64.deb` (written by Python, without dpkg); `tools/pack/installers.py` holds both. macOS keeps its .zip: the app
is dragged into Applications.

- **No administrator on Windows (C2).** The installer puts HackCAD into the member's own programs folder; an administrator can choose
  all users in its first dialog. The `.hackcad` type is registered in the member's or the computer's registry accordingly.
- **`.hackcad` opens with a double-click (C4).** macOS: the document type `org.hackpgh.hackcad.project` in `Info.plist`; Windows: the
  registry; Linux: the .deb's menu entry `org.hackpgh.HackCAD.desktop` and its file type `application/x-hackcad`.
- **Projects, settings and recovery are kept (C6).** They are in the member's own folders, which no installer writes and no
  uninstaller deletes; the .deb has no maintainer scripts, the Windows uninstaller removes only its own files.
- **Checksums (C7).** `SHA256SUMS` names every file of the release.
- **Signatures (C1)** need certificates that cost money and have not been bought. Each signing step runs only where its secrets are
  set, and otherwise writes a notice in the log and goes on:

| Secret | For |
|---|---|
| `MACOS_CERTIFICATE_P12` (base64), `MACOS_CERTIFICATE_PASSWORD`, `MACOS_SIGNING_IDENTITY` | Developer ID signature with the hardened runtime, instead of the ad-hoc one |
| `APPLE_ID`, `APPLE_TEAM_ID`, `APPLE_APP_PASSWORD` | notarising, stapling, then `stapler validate` and `spctl --assess` |
| `WINDOWS_CERTIFICATE_PFX` (base64), `WINDOWS_CERTIFICATE_PASSWORD` | `signtool` on `HackCAD.exe`, the installer and its uninstaller, then `signtool verify` |

- **winget.** The job `publish` writes the three manifests (`tools/package.py winget`) with the installer's SHA-256 and keeps them as the
  artifact `winget`; a person submits them to winget's repository.

`build.installers` (`tests/buildsystem/test_installers.py`) reads all of this back: the document type, the Inno Setup script (no
administrator, the registry, nothing deleted), the .deb (members, control, files, owners, no scripts), the winget checksum, and that
each signing step skips with a notice without its secrets.

## What has been proven

On a Mac with Apple silicon, on 21 December 2026 (issue #57), with the build of the preset `mac-arm64`:

- `make` took about 13 s. The zip is 36.6 MB, 107.6 MB unpacked: the app, five Qt frameworks, the 27 libraries of Open CASCADE,
  PlaneGCS and Dawn as separate files, three Qt plugins, `INSTALL.txt`, nine licence texts and their `README.txt`.
- `check` passed: started from a copy in a temporary folder with an empty home folder, the app loaded 626 libraries, all from the package or
  the system; `codesign --verify --deep --strict` accepted the ad-hoc signature, and `otool -L` found no path into the build folder, vcpkg,
  Homebrew or a home folder.
- Configured with `-DHACKCAD_VERSION=0.0.1`, the app printed `HackCAD 0.0.1` and `check --version 0.0.1` passed on its package.
- macOS's Gatekeeper refuses the app until it is allowed once in System Settings, as `INSTALL.txt` describes.

Not proven yet, because it needs GitHub (which has started no run since 21 December 2026, #325) or the other systems:

- The Linux and Windows packages have never been made; their steps are written, and `build.release` checks their file lists, the launcher's syntax
  and the install notes.
- The workflow itself has not run: the tag filter on GitHub, `gh run download` of the three packages and `gh release create`. Its logic is
  tested by `build.release` (which tags start it, which are refused, the order of the steps, that `publish` waits for all builds).

On the same Mac on 22 December 2026 (issue #138): `build.installers` passes; the macOS package with the `.hackcad` type still passes
`build.package` with its ad-hoc signature. Not proven: compiling the Windows installer, installing the .deb with dpkg, and every signature,
notarisation and the winget manifest against a real release; those run first on GitHub, and the signatures only once the secrets exist.

## Open points

- On Windows the app is a console program, so a console window opens beside it.
- Not built (R-APP-018): a universal macOS app (arm64 only), Windows and Linux for arm64, the AppImage and the Flatpak, and Help ▸ About
  with the licences and the source address (C5; the licences are in the package's `licenses` folder).
- The .deb names no `Depends`: it relies on the libraries every desktop has, as the .tar.gz does.
- The LGPL source offer points to the libraries' own places (and vcpkg's port of each); the sources are not kept with the release.
- The repository has no licence file of its own; `vcpkg.json` names MIT.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-21 | The page: packages, the release workflow, what has been proven (#57) |
| 2 | 2026-12-22 | One interpreter name per runner in the job `build` and `actions: read` for `publish` (#321) |
| 3 | 2026-12-22 | Installers (Windows setup.exe, .deb), `.hackcad` registered, signing and notarising when the secrets exist, checksums of every file (#138) |
