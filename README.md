# HackCAD-prototype

HackCAD is a CAD/CAM application designed for users unfamiliar with CAD software.  It provides the core parametric modelling toolset used by complete CAD solutions, but simplified to make the tools accessible to novices.  

## Overview

HackCAD's design is oriented around the needs of the [Hack Pittsburgh (HackPGH)](https://www.hackpgh.org) makerspace, and has project types based on the shop areas.  Each type of project shares the same engine, but the user interface is presented in a manner suitable for that area, with tools and terminology representative of that type of work.  The intention is that the app will "speak the language" of the user groups for each project type, emphasize the tools that are needed for the work, and keep the others out of the way.

## Project Types

### Woodworking

### 3D Printing

### Electronics

### Metalwork

## Supported Platforms

The application will support Windows, Mac, and Linux.  An iPad implementation is planned.  Since the developer does not have a Windows system, initial implementaiton will target Mac and Linux, with Windows builds tested after every implementation stage.

## Development Status

The project has had extensive UX design work completed and is beginning prototype development.  Due to the enormous scope (and lack of a supporting dev team), much of the implementation must AI-assisted, and is using the "Vibe It Out!" rapid prototyping system.  On completion of the prototype, a proper technical specification will be created with a cleaned up architecture for reimplementation as a production version of the application suitable for long term maintainence.

## Documentation

The project documentation is available on [GitHub Pages](https://hackpgh.github.io/HackCAD-prototype/), with the proposal design documents in the "designdocs" folder as a set of PDF files.  The proposal documents contain both the initial design, and a set of mock tutorials building different project types.  The purpose of these was to evaluate the user workflows to complete tasks and identify obstacles and possible improvements.

The documentation covers the user guide, project architecture / tech spec, implementation details recorded during development, and has an educational section explaining the technical details of the project, languages, frameworks and toolchains.

## Building

HackCAD is a C++20 core (Open CASCADE, PlaneGCS) behind a C interface, with a Qt 6 desktop shell. See the [platform feasibility review](designdocs/HackCAD%20Platform%20Feasibility%20Review.pdf) for the reasoning.

You need CMake 3.21 or newer, a C++20 compiler, Python 3.9 or newer, and the libraries.

**With vcpkg (recommended).** Clone [vcpkg](https://github.com/microsoft/vcpkg), run its bootstrap script and set `VCPKG_ROOT` to its folder. The libraries are then built at the versions pinned in `vcpkg.json`. The first build of Open CASCADE takes a while; later ones come from vcpkg's cache. On macOS and Linux, vcpkg also needs `pkg-config` (`brew install pkgconf`). Dawn, which draws the 3D view, is always built by vcpkg: no system offers it as a package.

**Linux.** The 3D view needs a Vulkan driver (on Ubuntu `mesa-vulkan-drivers`) and draws into X11 windows; under Wayland it works more slowly unless `QT_QPA_PLATFORM=xcb` is set. `tools/ci/linux_packages.sh` lists what Ubuntu needs for building.

```sh
cmake --preset mac-arm64          # or linux-x64, win-x64; needs Ninja
cmake --build --preset mac-arm64
ctest --preset mac-arm64
```

**Faster tests.** `python3 tools/run_tests.py` runs the same tests side by side, with as many at once as this computer has room for (`--preset` and `--jobs` choose otherwise; what follows goes to `ctest`, for example `-L core`). `ctest` alone runs them one after another, as CI does.

**Plain commands.** These use vcpkg when `VCPKG_ROOT` is set, and otherwise the libraries installed on your computer (with your own build of Dawn, or with `-DHACKCAD_BUILD_SHELL=OFF`). When one is missing, the first command stops and says which.

```sh
cmake -S . -B build && cmake --build build
ctest --test-dir build
```

**Qt.** If Qt 6.8 or newer is installed, name its folder in `CMAKE_PREFIX_PATH` (for example `export CMAKE_PREFIX_PATH=$HOME/Qt/6.12.1/macos`) and it is used; otherwise vcpkg builds Qt too. `-DHACKCAD_BUILD_SHELL=OFF` builds the core and its tests without Qt.

**Tutorial steps.** `ctest --preset mac-arm64 -L acceptance` runs the scripted tutorial steps (`acceptance.S7.01` and so on) in the real window. Each step saves a picture of the window in `build/<preset>/acceptance` and compares it with the accepted picture of the same system in `tests/acceptance/baselines/<os>/`. A step without one is listed as not accepted and does not fail; a step whose picture differs fails and leaves `<step>.new.png`, `<step>.baseline.png` and `<step>.diff.png`. CI offers the folder of each system as the download `acceptance-<preset>`. After looking at the pictures, accept them, then commit the baseline with the change that caused it:

```sh
python3 tools/baselines.py accept S7.01 --os linux --from <folder>   # one step; "all" for every step of the folder
```

Why each library was chosen, and under which licence, is in [docs/dependencies.md](docs/dependencies.md).

| | |
|---|---|
| Documentation site source | `../HackCAD.docs` (the `docs` branch, checked out as a worktree) |
| Specification | pinned in `.specitout/sdd.json` |

Structure, conventions and mandated practices follow the VibeItOut policies `impl-common`, `impl-app`, `impl-qt`, `impl-macos`, `impl-linux`, `impl-windows` (`vio-policy show <topic>`).
