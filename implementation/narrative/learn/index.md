---
title: Learn
---

# Learn: how HackCAD works and why

This section is for a developer new to HackCAD, or new to CAD software in general. It explains the
technical choices behind the project: the languages, frameworks, libraries and tools, and the CAD ideas
the code implements. It does not describe the code module by module; the
[Architecture](../architecture/index.md) pages do that as the code is built.

Source citations such as "(Feasibility review, p3)" point to the proposal documents in the repository's
`designdocs` folder: the *Platform Feasibility Review*, the *V1 Implementation Plan* and the
*Design Document*. Paragraphs marked **Background** are general explanation added for learners; they are
not claims from those documents.

!!! note "Prototype status"
    HackCAD is a VibeItOut prototype. The documents describe the **target** design. The code on `main`
    today is a small starting skeleton (the build system, a Qt window and the first function of the C interface), so most of what you read
    here is a plan that the build queue is working through. See [Process](process.md).

## The pages

| Page | What you learn |
|---|---|
| [Technology stack](stack.md) | Each language, framework and library, why it was chosen, and what was rejected. |
| [CAD concepts](cad-concepts.md) | B-rep solids, parametric history, sketches and constraints, naming, tessellation, assemblies, and CAM basics. |
| [Toolchain](toolchain.md) | CMake, vcpkg, compilers, tests, CI, doc comments, and how to build the repository now. |
| [Process](process.md) | How the prototype is developed with VibeItOut, and what happens after it. |

## How the system fits together

HackCAD is one C++20 core with a C interface, drawn by one WebGPU renderer, inside thin platform shells
(Feasibility review, p1; Design document, p42). A *shell* is the user-facing application for one
platform. Shells draw panels and pass commands; they never touch geometry directly (Feasibility review, p7).

```mermaid
flowchart TD
    subgraph Shells
        Qt["Qt 6 desktop app<br/>Windows, macOS, Linux"]
        Swift["SwiftUI slices<br/>iPad and Mac"]
        Web["Web UI over WASM<br/>after 1.0"]
    end
    Shells -->|commands in| CABI["C interface (C ABI)<br/>one versioned schema"]
    CABI -->|events and meshes out| Shells
    CABI --> Core["C++20 core<br/>document model, commands, features,<br/>parameters, CAM, exporters"]
    Core --> Kernel["Geometry kernel<br/>Open CASCADE (B-rep)"]
    Core --> Solver["Sketch solver<br/>PlaneGCS + Eigen"]
    Core --> Offsets["2D offsets and 3MF<br/>Clipper2, lib3mf"]
    Core -->|meshes and edge lines| Renderer["WebGPU renderer<br/>Dawn: Direct3D 12, Metal, Vulkan"]
    Renderer --> Shells
```

Reading the diagram from the top: a shell turns a user action into a command such as "extrude sketch 3 by
depth" and sends it through the C interface. The core records it, re-evaluates the affected parts of the
model using the kernel and the sketch solver, and sends back events and meshes. The renderer draws
the meshes and edge polylines that the core produces (Design document, p42). Geometry jobs run on worker
threads inside the core so the interface stays responsive, and a newer job cancels an older one.

The core exposes a **kernel adapter** (create, boolean, fillet, shell, tessellate, export) so that the
kernel could be replaced later without touching the shells (Feasibility review, p3).

**Background.** A C interface (ABI, application binary interface) is the lowest common denominator
between languages. Swift, C#, Python, JavaScript through WebAssembly, and C++ itself can all call plain C
functions, which is why the shells in different languages can share one core.
