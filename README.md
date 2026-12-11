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

| | |
|---|---|
| Build | `cmake -S . -B build && cmake --build build` |
| Test | `ctest --test-dir build` |
| Documentation site source | `../HackCAD.docs` (the `docs` branch, checked out as a worktree) |
| Specification | pinned in `.specitout/sdd.json` |

Structure, conventions and mandated practices follow the VibeItOut policies `impl-common`, `impl-app`, `impl-qt`, `impl-macos`, `impl-linux`, `impl-windows` (`vio-policy show <topic>`).
