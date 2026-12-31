---
title: Technology stack
---

# Technology stack

This page lists each technology HackCAD uses (or plans to use), why, and which alternatives were
rejected. The reasoning comes from the *Platform Feasibility Review*, accepted 9 December 2026, and the
"Technology decisions" table of the Design Document.

## What the stack must support

The review ranks six needs, in order (Feasibility review, p2):

1. **Windows first.** Most makerspace machines run Windows, although development happens on macOS and Linux.
2. **One shared core.** Geometry, parameters, CAM and exports are written once; shells only draw panels.
3. **iPad and Mac App Store slices** built from the same core.
4. **A web version later**, from the same core compiled to WebAssembly, not a second implementation.
5. **Few, pinned dependencies**, so one developer can update, audit and rebuild everything.
6. **MIT licence** for HackCAD's own code; LGPL libraries acceptable, GPL not.

## The layers

| Layer | Choice | Why (Feasibility review, p1, p3-4) |
|---|---|---|
| Core language | C++20, with a C ABI for shells | Same language as the kernel and solver, so one toolchain; compiles to every target including WASM |
| Geometry kernel | Open CASCADE 8 (OCCT) | The only open B-rep kernel with fillets, shelling, STEP and booleans at production quality; builds for all targets |
| Sketch solver | PlaneGCS (from FreeCAD), with Eigen | C++, LGPL; SolveSpace's solver is GPL, so it is out |
| 2D offsets for CAM | HackCAD's own code | Arcs stay arcs and nothing is rounded twice; the review had planned Clipper2 ([Toolpaths](../architecture/toolpaths.md#the-offset)) |
| 3MF export | lib3mf | Colours and plates (BSD-2) |
| Renderer | WebGPU through Dawn natively; the browser's WebGPU on the web | One renderer for Direct3D 12, Metal, Vulkan and browsers |
| Desktop shell | Qt 6 | Trees, tables, docking, dialogs, touch; no npm; LGPL works for an MIT app |
| iPad and Mac slices | SwiftUI apps over `HackCADCore.xcframework` | Small touch-first apps per user group, native App Store builds with Metal |
| Web (after 1.0) | Core to WASM with Emscripten, small TypeScript UI | Reuses the core and renderer; a strict dependency budget keeps npm small |
| Tests | GoogleTest | Already in the test plan |

The Design Document also lists OpenCAMLib (LGPL-2.1+) for 3D and relief toolpaths and a GPU height field
for stock simulation (Design document, p43). The review counts about eight libraries for the whole core,
each pinned in a vcpkg manifest (Feasibility review, p4).

## Why a C++20 core

The kernel decides the core language. Open CASCADE is C++, and nothing in Rust or .NET replaces it yet
(Feasibility review, p2). The review compares four options (p4):

- **C++20** (chosen): no binding layer, and Emscripten, Xcode and MSVC all support it well. The cost is
  that memory safety is on you, so the plan uses sanitizers, fuzzing and clang-tidy in CI.
- **Rust over Open CASCADE**: safer, but needs bindings to a huge C++ API and two toolchains on every
  target, including iOS and WASM.
- **Rust with a Rust kernel**: one safe language, but the Rust kernels are not ready for CAD-quality fillets
  and shells. The review lists Fornjot (archived), truck and its fork, and newer crates as "watch" or "no".
- **C# (.NET) over a C++ core**: a second runtime on iOS and the web, and garbage collection with large
  meshes; it still needs the C++ core.

Parasolid, the industry kernel, is rejected because of its paid licence (Feasibility review, p3).

## Why a C interface

The shell talks to the core through a C ABI: commands in, events and meshes out, one versioned schema.
Every shell calls the same functions in-process. The rejected alternative was a separate engine process
over IPC, which was the design of the Electron prototype (Design document, p43).

## Why Qt for the desktop shell

Qt gives standard model trees, property panels, tables, docking and shortcuts; FreeCAD and many commercial
CAD tools use it. It is one dependency with no npm. A Qt window hands its native handle to Dawn, which
draws with Direct3D 12, Metal or Vulkan. Its costs are its size and licence management (Feasibility
review, p6). The review keeps a runner-up, a native webview shell (Positron on Windows, WKWebView on
Apple), and schedules a one-week decision spike in iteration 0 to compare the two before committing
(Feasibility review, p1-2, p11).

The other UI options (Slint, Avalonia, Flutter, fully native per platform) are tabulated on p5-6 of the
review. Fully native UIs are the right fit only for the small iPad slices.

## Alternatives rejected

- **Electron.** Fails three needs: it cannot run on iPad, its web version does not share a native core, and
  Node and npm bring hundreds of transitive packages. It also ships a full Chromium per app. It is kept
  only as a throwaway prototype (Feasibility review, p2).
- **.NET.** Adds a runtime that the iPad and web builds cannot share (Feasibility review, p1).
- **Rust kernels.** Not production quality for fillets and shells yet; watched, and replaceable behind the
  kernel adapter if one matures.
- **Own kernel.** Years of work (Design document, p43).
- **three.js on WebGL 2 or a native renderer per OS.** Rejected in favour of one WebGPU renderer (Design
  document, p43).

## Licensing

HackCAD's own code is MIT (Design document, p58). The review's position (Feasibility review, p9):

| Component | Licence | Position |
|---|---|---|
| HackCAD code | MIT | Fine, including paid apps |
| Open CASCADE, PlaneGCS | LGPL-2.1 (OCCT with an exception) | Acceptable because the source is public so users can relink; link dynamically on desktop |
| Qt (desktop only) | LGPL-3 | Not used in the slices, so no iOS question arises |
| Dawn, Eigen, lib3mf | BSD, MPL | Fine |
| Anything GPL | GPL | Avoid: GPL terms conflict with App Store terms |

The review states this is a technical reading, not legal advice, and recommends a licence review before the
first paid release.

**Background.** LGPL lets a program use a library without becoming LGPL itself, provided users can
replace the library. Dynamic linking (a shared library) makes that easy; static linking needs extra care.
