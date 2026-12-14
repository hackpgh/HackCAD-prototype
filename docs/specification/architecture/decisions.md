---
title: "Technical decisions"
spec_version: 0.2.0
status: draft
updated: 2026-12-14
page_id: ARCH.3
---

# Technical decisions

#### ADR-1 — Qt is the desktop shell

**Context.** The desktop app needs model trees, tables, docking panels, dialogs and shortcuts on Windows, macOS and Linux, around a 3D view drawn by our own renderer. The feasibility review compared seven ways to build it and recommended Qt, with a native webview as runner-up and a one-week trial of both in the first iteration (SRC-17#p5-6, SRC-17#p11).

**Decision.** The desktop shell is Qt 6 Widgets in C++, under the LGPL. The developer settled this on 2026-12-14 (plan section 0, DEC-1), so the trial is not run.

**Consequences.** Standard widgets cover almost the whole interface, there is one vendor and no npm, and a Qt window hands its native handle to the renderer. In return the app carries Qt's size and licence duties: Qt is linked dynamically and only LGPL modules are used. Interface work may be slower than with web pages (SRC-15#p62). The shell stays thin, so changing the toolkit later costs interface work only (SRC-17#p11). Qt is not used in the iPad or web versions.

| | Statement |
|---|---|
| D1 | The desktop shell is built with Qt 6 Widgets in C++, linked dynamically under the LGPL |
| O1 | rejected: native webview (Positron, WKWebView) — faster interface changes, but mixing a native 3D surface with a webview is awkward on every OS |
| O2 | rejected: Electron — cannot run on iPad, brings hundreds of npm packages and ships a whole browser per app |
| O3 | rejected: Slint, Avalonia and Flutter — too few CAD-grade widgets, a .NET runtime on every target, or a third language |
| O4 | rejected: a separate native interface per OS — too much work for the full app; right only for the small iPad slices |
| C1 | The shell MUST stay replaceable: no geometry, parameter or file rule is written in Qt code |
| C2 | Only Qt modules available under the LGPL may be used |

---

#### ADR-2 — A C++20 core behind a C interface

**Context.** The same geometry, parameters, CAM and exports must serve the desktop app now, small iPad apps and a web version later (SRC-17#p2). The kernel and the sketch solver are C++ libraries, and the first prototype ran its engine as a separate process beside Electron (SRC-15#p43).

**Decision.** HackCAD's core is one C++20 library, with no user-interface code in it, behind a C interface. Every shell calls it in the same process: commands in, events and meshes out, with one versioned schema.

**Consequences.** One language and one toolchain serve every target, and there is no binding layer to the kernel. Rules are tested without a window. Memory safety is our own job, so CI runs sanitizers and the interface is fuzzed (SRC-17#p4, SRC-17#p10). A crash in the core takes the app down with it, which is why commands are journalled and kernel errors are caught per feature. The interface is a contract: changes to it are versioned and tested.

| | Statement |
|---|---|
| D1 | All model logic lives in one C++20 library behind a C interface that shells call in-process |
| O1 | rejected: Rust over Open CASCADE — safer, but needs bindings to a huge C++ library and two toolchains on every target |
| O2 | rejected: Rust with a Rust kernel — no Rust kernel does fillets and shells at CAD quality yet |
| O3 | rejected: C# over a C++ core — a second runtime that the iPad and web builds cannot share, and still a C++ core |
| O4 | rejected: a separate engine process — the Electron prototype's design; adds message passing and cannot run on iPad |
| C1 | The core builds and passes its tests with no Qt, no display and no network |
| C2 | Interface messages carry a schema version, and contract tests check every one of them |

---

#### ADR-3 — Open CASCADE behind a kernel adapter

**Context.** Parametric solid modelling needs booleans, fillets, shells, STEP and hidden lines at production quality. Writing a kernel takes years, Parasolid costs money that does not fit a free app, and the Rust kernels are too young (SRC-15#p43, SRC-17#p3).

**Decision.** HackCAD uses Open CASCADE 8 (LGPL-2.1 with an exception) and hides it behind a kernel adapter. The sketch solver (PlaneGCS) is wrapped in the same way by the solver component.

**Consequences.** We get a proven kernel that builds for every target, including iPadOS and WebAssembly. We also get its weaknesses: fillets and booleans sometimes fail, so each operation is checked, errors are caught per feature, and the user is told what would work (SRC-15#p61). Faces have no lasting identity in the kernel, so HackCAD names them itself. Because nothing outside the adapter includes a kernel header, another kernel could replace it. Open CASCADE is large; its viewer modules are left out, since HackCAD draws with its own renderer.

| | Statement |
|---|---|
| D1 | Open CASCADE 8 is the geometry kernel, and only the kernel adapter may use it |
| O1 | rejected: our own kernel — years of work |
| O2 | rejected: Parasolid — paid licence, in conflict with a free MIT app |
| O3 | rejected: Rust kernels (Fornjot, truck, BREP_kernel) — archived, incomplete or months old; watched for later |
| O4 | rejected: SolveSpace's sketch solver in place of PlaneGCS — GPL-3.0 |
| C1 | Kernel types do not appear in features, files or the C interface |
| C2 | Persistent names are HackCAD's own and do not depend on the kernel |

---

#### ADR-4 — One WebGPU renderer through Dawn

**Context.** The 3D view must be fast on five-year-old lab PCs and later work on iPad and in browsers. Each platform has its own graphics interface: Direct3D 12, Metal or Vulkan (SRC-15#p44, SRC-15#p57).

**Decision.** One renderer is written against WebGPU. On the desktop it runs through Dawn; on the web the browser provides WebGPU.

**Consequences.** There is one renderer to write and test, and step pictures, thumbnails and test captures use the same code off-screen. Dawn is large and slow to build, so a prebuilt package is used; `wgpu-native` offers the same interface if Dawn becomes a burden (SRC-17#p10). Machines without Direct3D 12, Metal or Vulkan are below the hardware floor. CI machines often have no graphics card, so tests there run on a software device, and pictures are compared per operating system only.

| | Statement |
|---|---|
| D1 | One renderer is written against the WebGPU interface and runs through Dawn on the desktop |
| O1 | rejected: three.js on WebGL 2 — works only inside a browser |
| O2 | rejected: a native renderer for each OS — the same work three times |
| O3 | rejected: Open CASCADE's own viewer — ties the view to the kernel and is not WebGPU, so it could not serve the web version |
| C1 | The renderer takes meshes only and is shared by all shells |
| C2 | Only the WebGPU interface is used, so Dawn can be swapped for another implementation |

---

#### ADR-5 — MIT licence, LGPL linked dynamically, no GPL

**Context.** HackCAD is free, made for nonprofit makerspaces, and other open projects should be able to reuse its code (SRC-15#p1, SRC-15#p58). Later iPad apps go through the App Store, whose terms conflict with the GPL (SRC-17#p2, SRC-17#p9). The kernel, sketch solver and Qt are LGPL.

**Decision.** HackCAD's own code is MIT. LGPL libraries are linked dynamically on the desktop and their sources are offered. GPL code is not linked. Every library is evaluated and recorded before it is added: how hard the feature is, how stable the library is, what it pulls in, how much of it we would use, and its licence.

**Consequences.** A user can replace any LGPL library with their own build, so packages carry them as separate files, and the vcpkg triplets must be the dynamic ones, because the default macOS and Linux triplets link statically. Every package includes the licence texts. SolveSpace's solver is out, and so is linking Freerouting; a GPL tool could only be run as a separate program. The design document allows GPL "only if unavoidable" (SRC-15#p58); the later feasibility review rules it out, and this decision follows the review. The licence list should be checked by someone qualified before the first paid release (SRC-17#p10).

| | Statement |
|---|---|
| D1 | HackCAD's code is MIT; LGPL libraries are linked dynamically on the desktop; GPL code is never linked |
| O1 | rejected: MPL-2.0 for our own code — kept only as a fallback |
| O2 | rejected: GPL libraries where convenient — conflict with App Store terms and with reuse by others |
| O3 | rejected: static linking of LGPL libraries on the desktop — users could not replace the library |
| C1 | No library is added without a recorded evaluation and a pinned version |
| C2 | Every package contains the licence of every library in it and says where its source is |

---

#### ADR-6 — Stateless evaluation with a command log

**Context.** Members must be able to change any earlier dimension and trust that the model rebuilds, undo without limit, and lose nothing in a crash (SRC-15#p2, SRC-15#p18, SRC-15#p57). Editing must stay fast while the model is recomputed.

**Decision.** A document stores intent only, as an ordered list of features with settings. Each feature is a pure function of its inputs, with results cached by input hash. Every change is a serialisable command in one log.

**Consequences.** Features can be tested one by one, results can be reused or thrown away, and work can run on other threads and be cancelled. Undo, redo, autosave and crash replay are one mechanism (SRC-15#p44-45). The same cache gives the history bar its pictures at little cost. In return, every feature function must really be pure, names for faces must be stable from the first day, and opening a file without its cache means a full rebuild, which is why rebuild time has a budget.

| | Statement |
|---|---|
| D1 | The document stores features and parameters, not shapes; features are pure functions cached by input hash; every change is a logged command |
| O1 | rejected: storing shapes as the source of truth — edits would not flow through, and files would depend on the kernel version |
| O2 | rejected: undo by copying the whole document — does not give crash replay and grows with the model |
| O3 | rejected: features that change a shared shape in place — cannot be cached, cancelled or tested alone |
| C1 | A feature function reads only its inputs and parameters |
| C2 | Deleting every cached shape never changes the model |

---

#### ADR-7 — App-to-app screenshot baselines

**Context.** The V1 plan makes tutorial steps the acceptance tests and compares the app's window with the tutorial screenshots (SRC-29#p1, SRC-29#p7). Those pictures were drawn by scripts during design, before the app existed, so the real app will never match them closely.

**Decision.** Pictures are compared app to app. The first capture of a step that a person accepts becomes the baseline for that step and operating system; later captures are compared with it. Tutorial pictures guide the design and are never compared. The developer settled this on 2026-12-14 (plan section 0).

**Consequences.** A difference means the app changed, which is what a regression test should say. Someone must look at the first capture and at every intended change, so accepting a baseline is a deliberate, documented command that shows up in review. Whether a step is right is decided by checks on the model, not by the picture. Baselines are kept per operating system, because fonts and graphics drivers differ.

| | Statement |
|---|---|
| D1 | Acceptance pictures are compared with the app's own earlier accepted capture of the same step on the same operating system |
| O1 | rejected: comparing with tutorial images — they are drawings of an intended design and would always differ |
| O2 | rejected: no picture comparison — layout and drawing faults would pass unnoticed |
| O3 | rejected: accepting new pictures automatically — regressions would become the baseline |
| C1 | Whether a step is right is decided on model state; a picture that differs from its baseline fails the step as a regression |
| C2 | Baselines change only through the accept command |

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.2.0 | 2026-12-14 | Page created |
