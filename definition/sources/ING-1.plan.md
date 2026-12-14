---
id: ING-1.plan
batch: ING-1
title: "Staged implementation plan for HackCAD V1 (from ING-1)"
planner: agent:prototype-planner
recorded: 2026-12-11
status: proposed
sources: [SRC-1, SRC-2, SRC-3, SRC-4, SRC-5, SRC-6, SRC-7, SRC-8, SRC-9, SRC-10, SRC-11, SRC-12, SRC-13, SRC-14]
---

# ING-1 plan: HackCAD V1 in stages

This plan is a proposal. vibe-plan applies it once the developer confirms it. It changes no items or
issues itself. Starting state: no features, no specification items, no open issues, and only the
qt-app template (`src/core/title.*`, `src/main.cpp`, `tests/core_tests.cpp` written with Qt Test).

**Backbone.** The stages follow SRC-14's iterations (SRC-14#p2–p5). Stage `Sn` is iteration *n*,
through 1.0 (iteration 16). Each stage is milestone `Sn <name>`. S17 (iPad) and S18 (web) are deferred
and have no issue drafts. Each stage's exit check is its SRC-14 acceptance steps plus its gate.

**Tutorial key** (scenario → source): S1 mill stand = SRC-9 · S3 router table = SRC-7 · S4 cast frame =
SRC-8 · S5 coffee table = SRC-12 · S6 handheld = SRC-6 · S7 Gridfinity bins = SRC-11 · S8 flying
toaster = SRC-10. **There is no S2 camera-slider tutorial in the batch** (see Q1).

**Priorities.** Must → `high`. Should → `medium`. Could → `low`. These follow SRC-2's MoSCoW and the UF
allocation in SRC-14#p5–p6. Enabling work (build, core, harness) is `high`. An issue's `depends-on`
names draft IDs (`S3-1`). Draft IDs are replaced by issue numbers when the drafts are filed.

**Sizing.** Each draft is meant to fit one fresh implementer session, tests first. SRC-14's L
iterations are split into 7–12 drafts.

---

## 1. Areas

### Definition areas (`definition/areas.md`, rows to add)

These areas come from SRC-2's requirement prefixes (SRC-2#p14–p34). TU, UF and MX are not areas: each
row of those groups goes to the area of the tool it changes, as SRC-14#p5 assigns UF items to "the
iteration that builds the tool".

| Code | Title | Carries |
|---|---|---|
| APP | App and documents | AP-1, AP-2, AP-3, file format, tester reports, installers, NFR |
| TYPE | Project types and workspaces | PT-1–3, TU-1, UF-11, UF-109, UF-110 |
| VIEW | Viewport and display | VW-1, VW-3, UF-25, UF-80, UF-112, MX-10, UF-79 |
| SKT | Sketching | SK-1–12, UF-05, UF-23, UF-42, UF-87–91, UF-108 |
| PRM | Parameters and variants | PM-1, PM-4–6, TU-4, MX-8, UF-68, UF-69, UF-71 |
| HIST | History and rebuild | PM-2, PM-3, UF-81–86, UF-111 |
| FEAT | Modelling features | FT-1–6, P3-2, TU-3, TU-5, MX-4, MX-7, UF-13, UF-16, UF-30, UF-35, UF-59, UF-67 |
| LIB | Component library | LB-1–3, UF-04, UF-06, UF-24, UF-70, UF-72 |
| XCH | Import and export | EX-1–3 |
| PRT | 3D printing | P3-1, P3-3, UF-62, UF-78 |
| DRW | Drawings | VW-2, MC-3 (tables), MC-4, UF-09, UF-36, UF-54 |
| FAB | Fabrication process | MX-1, TU-2, UF-66 |
| WOOD | Woodworking | WW-1–6, TU-9, MX-9, UF-02, UF-03, UF-08, UF-28, UF-29, UF-31, UF-48–53 |
| MACH | Machining and casting | MC-1–3, MX-11, TU-10, UF-38–41, UF-44, UF-46 |
| CAM | CAM | CM-1–11, MX-2, MX-3, EL-3, UF-26, UF-27, UF-32–34, UF-37, UF-43, UF-45, UF-63 |
| ASM | Assemblies | AS-1–3, MX-5, UF-17, UF-77, UF-89 (link), UF-90, UF-105 |
| MOT | Mechanisms and motion | AS-2 (links), AS-4, MX-6, EL-6, TU-6, TU-7, UF-10, UF-12, UF-14, UF-15, UF-19, UF-47, UF-65, UF-73–75 |
| ELEC | Electronics | EL-1, EL-2, EL-5, TU-8, UF-01, UF-07, UF-18, UF-20, UF-55–58, UF-60, UF-61, UF-64, UF-76, UF-92–107 |

### Design areas (`design/areas.md`, rows to add)

| Code | Title | Realizes (SRC-2#p8–p10, SRC-3 walkthroughs) |
|---|---|---|
| SHELL | Start screen, application shell, tabs, toolbar, search | navigation map, 12 regions (SRC-3#p2–p5) |
| MODEL | Model workspace: features, preview, history | UC-01 → UC-MODEL-01, UC-10 → UC-MODEL-02 |
| SKETCH | Sketch mode, constraints, corners, dimensions | (inside UC-MODEL-01) |
| PARAM | Parameters panel, variants | UC-02 → UC-PARAM-01 |
| LIB | Library rail, templates, gallery | UC-08 → UC-LIB-01 |
| ASM | Assembly workspace | UC-03 → UC-ASM-01 |
| MOTION | Motion tools and studies | UC-09 → UC-MOTION-01, UC-14 → UC-MOTION-02 |
| DRAW | Drawing workspace | UC-05 → UC-DRAW-01 |
| EXPORT | Export dialog | UC-06 → UC-EXPORT-01, UC-07 → UC-EXPORT-02 |
| PRINT | Print tab | UC-12 → UC-PRINT-01 |
| WOOD | Woodworking tools and plans | UC-11 → UC-WOOD-01 |
| MACH | Machining annotations, casting | UC-15 → UC-MACH-01 |
| ELEC | Board, breadboard, schematic | UC-04 → UC-ELEC-01, UC-13 → UC-ELEC-02 |
| CAM | CAM workspace | UC-16–19 → UC-CAM-01–04 |
| HELP | Guided mode, hints, tutorial, problem reports | AP-2, PT-2, tester feedback |

SRC-2's `UC-nn` numbers clash with the definition's per-feature `F-AREA-n.UC-k` and the design's
`UC-AREA-nn`. Each design use case names its SRC-2 number in `source:` (for example
`SRC-2#p9 UC-04`) and never reuses it as an ID.

---

## 2. Proposed features

These are candidates only. vibe-plan creates each feature in the stage that first needs it. Each AC
comes from a tutorial step outcome (for example `AC2: … (SRC-11#step-3)`).

| Feature | Title | Requirements | Sources |
|---|---|---|---|
| F-APP-1 | Projects and .hackcad documents | file format, AP-3 | SRC-2#p45–p47, SRC-2#p18 |
| F-APP-2 | Undo, autosave and crash recovery | AP-1, NFR reliability | SRC-2#p18, SRC-2#p44, SRC-2#p56 |
| F-APP-3 | Problem reports from inside the app | — | SRC-14#p8–p9, SRC-4#p8 |
| F-APP-4 | Hints, error coach and built-in tutorial | AP-2, UF-21, UF-22 | SRC-2#p18, SRC-3#p5 |
| F-APP-5 | Installers, offline use, accessibility, localisation | NFR table | SRC-2#p56–p57 |
| F-TYPE-1 | Project type at creation, switchable, Show all tools | PT-1 | SRC-2#p4–p6, SRC-2#p19 |
| F-TYPE-2 | Type profiles as data files | PT-3 | SRC-2#p19, SRC-2#p44 |
| F-TYPE-3 | Workspace tabs and tool sets | TU-1, UF-11 | SRC-2#p21, SRC-2#p23, SRC-2#p34 |
| F-TYPE-4 | Guided mode | PT-2 | SRC-2#p4, SRC-2#p19, SRC-3#p1 |
| F-TYPE-5 | Picture toolbar | UF-109, UF-110 | SRC-2#p33, SRC-13 |
| F-VIEW-1 | 3D viewport, view cube, standard views | VW-1, UF-25 | SRC-2#p18, SRC-2#p25 |
| F-VIEW-2 | Display modes | VW-3 | SRC-2#p18 |
| F-VIEW-3 | Section view | VW-1 | SRC-2#p18 |
| F-VIEW-4 | See-through occluders | UF-80 | SRC-2#p30, SRC-3#p6 |
| F-VIEW-5 | Status block | UF-112 | SRC-2#p33 |
| F-VIEW-6 | Appearance materials | MX-10, UF-79 | SRC-2#p21, SRC-2#p30 |
| F-SKT-1 | Sketch on any face or plane | SK-1, UF-05 | SRC-2#p14, SRC-2#p23, SRC-2#p44 |
| F-SKT-2 | Sketch tools | SK-2 | SRC-2#p14, SRC-5#p18 |
| F-SKT-3 | Constraints in plain words | SK-3, SK-7 | SRC-2#p14–p15, SRC-2#p38–p39, SRC-5#p6–p11 |
| F-SKT-4 | Degrees of freedom shown | SK-6 | SRC-2#p15, SRC-2#p38 |
| F-SKT-5 | Conflict card | SK-8 | SRC-2#p15, SRC-2#p39 |
| F-SKT-6 | Project model edges and part features | SK-4, UF-42 | SRC-2#p14, SRC-2#p26 |
| F-SKT-7 | Corners panel | SK-9 | SRC-2#p15, SRC-2#p39, SRC-5#p14–p17 |
| F-SKT-8 | Dimensions and dimension styles | SK-10–12, UF-23 | SRC-2#p15–p16, SRC-2#p39–p40, SRC-5#p9–p13 |
| F-SKT-9 | Equation curves and sketch text | SK-5 | SRC-2#p14 |
| F-SKT-10 | Sketch reuse: Sketches panel, Copy, reference overlays | UF-87, UF-88, UF-108 | SRC-2#p30, SRC-2#p33, SRC-13#p8 |
| F-SKT-11 | Linked and interface sketches | UF-89, UF-90 | SRC-2#p31, SRC-2#p45 |
| F-PRM-1 | Named parameters and =name fields | PM-1, PM-5 | SRC-2#p16–p17, SRC-2#p38, SRC-5#p4–p5 |
| F-PRM-2 | Parameter scopes and sets | PM-6 | SRC-2#p17, SRC-2#p38, SRC-5#p5 |
| F-PRM-3 | Design tables, variants and configurator | PM-4, MX-8, UF-69, UF-71 | SRC-2#p17, SRC-2#p21, SRC-11 |
| F-PRM-4 | Conditional features | TU-4, UF-68 | SRC-2#p21, SRC-2#p29 |
| F-HIST-1 | Editable history timeline | PM-2 | SRC-2#p16, SRC-3#p5 |
| F-HIST-2 | Edits keep downstream references; failed rebuild recovery | PM-3 | SRC-2#p16, SRC-2#p44, SRC-2#p9 UC-10 |
| F-HIST-3 | Step pictures and Split view | UF-111 | SRC-2#p33, SRC-2#p44 |
| F-HIST-4 | Editing an earlier step | UF-81, UF-82, UF-83, UF-86 | SRC-2#p30, SRC-13#p5 |
| F-HIST-5 | Final result while sketching | UF-84, UF-85 | SRC-2#p30, SRC-13#p7 |
| F-FEAT-1 | Push-pull, extrude, revolve, sweep, loft | FT-1, UF-30 | SRC-2#p16, SRC-2#p25 |
| F-FEAT-2 | Live ghost preview | FT-4 | SRC-2#p16, SRC-2#p44 |
| F-FEAT-3 | Fillet and chamfer edge groups | FT-2, FT-5 | SRC-2#p16, SRC-2#p39 |
| F-FEAT-4 | Shell, draft, two-part enclosure | FT-2, UF-59 | SRC-2#p16, SRC-2#p28 |
| F-FEAT-5 | Holes and threads | FT-2 | SRC-2#p16 |
| F-FEAT-6 | Patterns, mirror, multi-body | FT-3, UF-13, UF-35 | SRC-2#p16, SRC-2#p24, SRC-2#p26 |
| F-FEAT-7 | Split a body | P3-2 | SRC-2#p7, SRC-2#p19 |
| F-FEAT-8 | Fits on features | TU-3, UF-16 | SRC-2#p21, SRC-2#p24 |
| F-FEAT-9 | Edge profile | TU-5, UF-67 | SRC-2#p21, SRC-2#p29 |
| F-FEAT-10 | Bend with flat pattern | FT-6 | SRC-2#p16, SRC-2#p40 |
| F-FEAT-11 | Decoration: import, emboss, engrave, scales | MX-4, UF-31 | SRC-2#p13, SRC-2#p20, SRC-2#p25 |
| F-FEAT-12 | Print features: snap fit, living hinge, diffuser, lip | MX-7 | SRC-2#p21 |
| F-LIB-1 | Built-in library and templates | LB-1, UF-24 | SRC-2#p17, SRC-2#p47–p50 |
| F-LIB-2 | Insert as Reference, Part or Footprint | LB-2, UF-04, UF-06 | SRC-2#p17, SRC-2#p10 UC-03, SRC-2#p50 |
| F-LIB-3 | Publishing, sample gallery, space library | LB-3, UF-70, UF-72 | SRC-2#p18, SRC-2#p50 |
| F-XCH-1 | STL export | EX-1 | SRC-2#p51 |
| F-XCH-2 | 3MF with colours and plates | EX-3, P3-1 | SRC-2#p51 |
| F-XCH-3 | STEP import/export; mesh references | EX-2 | SRC-2#p18 |
| F-XCH-4 | DXF, SVG and PDF export | EX-1 | SRC-2#p51 |
| F-PRT-1 | Printer profiles, clearances, bed check | P3-3 | SRC-2#p7, SRC-2#p19 |
| F-PRT-2 | Colour and filament slot per body and face | P3-1, UF-78 | SRC-2#p7, SRC-2#p19 |
| F-PRT-3 | Print prep: orient, supports, plate packing | P3-1, UF-62 | SRC-2#p19, SRC-2#p28 |
| F-DRW-1 | Drawing sheets and projected views | VW-2 | SRC-2#p11 UC-05, SRC-2#p18 |
| F-DRW-2 | Section views and model dimensions on sheets | VW-2, UF-36 | SRC-2#p11, SRC-2#p26 |
| F-DRW-3 | Hole tables and thread callouts | MC-3 | SRC-2#p20 |
| F-DRW-4 | GD&T basics and general tolerance block | MC-4 | SRC-2#p8, SRC-2#p20 |
| F-FAB-1 | Fabrication process per part | MX-1, TU-2, UF-66 | SRC-2#p13, SRC-2#p20–p21, SRC-2#p45 |
| F-WOOD-1 | Stock library | WW-1, UF-28 | SRC-2#p6, SRC-2#p19 |
| F-WOOD-2 | Cut parts from stock with grain | WW-2, UF-08, UF-29 | SRC-2#p6, SRC-2#p19 |
| F-WOOD-3 | Joinery | WW-3, UF-49 | SRC-2#p19 |
| F-WOOD-4 | Cabinet, drawers, glue-up, mill-to | TU-9, UF-02, UF-03, UF-51 | SRC-2#p22, SRC-9 |
| F-WOOD-5 | Turning profile and 1:1 template | MX-9, UF-48, UF-50, UF-54 | SRC-2#p21, SRC-12 |
| F-WOOD-6 | Inlay | UF-52 | SRC-2#p27, SRC-12 |
| F-WOOD-7 | Plans, cut list, lumber order, sheet layout | WW-5, WW-6, TU-9, UF-53 | SRC-2#p6, SRC-2#p19 |
| F-WOOD-8 | Test fit and exploded build order | WW-4 | SRC-2#p6, SRC-2#p19 |
| F-MACH-1 | Metal stock library | MC-1 | SRC-2#p8, SRC-2#p20 |
| F-MACH-2 | Tolerances and ISO 286 fits | MC-2 | SRC-2#p20 |
| F-MACH-3 | Hole wizard with thread standards | MC-3 | SRC-2#p8, SRC-2#p20 |
| F-MACH-4 | Mark as machined | (S4 tutorial) | SRC-8#step-6 |
| F-MACH-5 | Casting patterns | MX-11, TU-10, UF-38–41, UF-44, UF-46 | SRC-2#p21–p22, SRC-2#p26–p27 |
| F-CAM-1 | Jobs, setups and two-sided flips | CM-1, MX-3, UF-26, UF-27 | SRC-2#p33, SRC-2#p20, SRC-2#p25 |
| F-CAM-2 | 2.5D operations | CM-2, MX-2, UF-45 | SRC-2#p33, SRC-2#p20 |
| F-CAM-3 | Tool library, feeds and speeds | CM-5, CM-6, UF-32, UF-33, UF-37 | SRC-2#p34 |
| F-CAM-4 | Toolpath and stock simulation | CM-7, UF-43 | SRC-2#p34, SRC-2#p55 |
| F-CAM-5 | Safe G-code posting | CM-8, UF-34 | SRC-2#p34, SRC-2#p55 |
| F-CAM-6 | Machine setup and air cut | (UC-19), UF-63 | SRC-2#p10 UC-19, SRC-2#p55 |
| F-CAM-7 | Relief from depth maps | CM-3, CM-4 | SRC-2#p34 |
| F-CAM-8 | PCB isolation milling | EL-3 | SRC-2#p20, SRC-2#p10 UC-18 |
| F-CAM-9 | Adaptive, rest and rotary machining | CM-9–11 | SRC-2#p34 |
| F-ASM-1 | Instances and sub-assemblies | AS-1, MX-5 | SRC-2#p17, SRC-2#p20 |
| F-ASM-2 | Joints | AS-2, UF-17, UF-77 | SRC-2#p17, SRC-2#p10 UC-03 |
| F-ASM-3 | Explode, interference, BOM by process | AS-3, UF-66 | SRC-2#p17 |
| F-ASM-4 | Part positioning constraints | UF-105 | SRC-2#p32, SRC-2#p45 |
| F-MOT-1 | Gear, belt, lead screw and rack links; drive | AS-2, EL-6, UF-10, UF-12, UF-14, UF-15 | SRC-2#p17, SRC-2#p20, SRC-2#p23–p24 |
| F-MOT-2 | Drag-to-test and motion studies | AS-4, TU-7, UF-19, UF-65, UF-75 | SRC-2#p17, SRC-2#p22, SRC-2#p29 |
| F-MOT-3 | Linkages and mechanism mirroring | MX-6, TU-6, UF-73, UF-74 | SRC-2#p20, SRC-2#p22, SRC-2#p29 |
| F-MOT-4 | Spring and lift hardware check | UF-47 | SRC-2#p27, SRC-12 |
| F-ELEC-1 | KiCad board link | EL-1 | SRC-2#p7, SRC-2#p19, SRC-2#p44 |
| F-ELEC-2 | In-app 1–2 layer boards and route assist | EL-2, UF-56, UF-101, UF-104 | SRC-2#p7, SRC-2#p19, SRC-2#p28 |
| F-ELEC-3 | One netlist, three views; proto boards | UF-92–94, UF-96, UF-98, UF-99 | SRC-2#p7, SRC-2#p31–p32, SRC-2#p44 |
| F-ELEC-4 | Promote and auto layout | UF-100, UF-102, UF-103, UF-106 | SRC-2#p7–p8, SRC-2#p32 |
| F-ELEC-5 | Enclosure from board, place from case | EL-5, UF-55, UF-60, UF-64, UF-107 | SRC-2#p8, SRC-2#p20, SRC-2#p28, SRC-2#p32 |
| F-ELEC-6 | Wiring list and pin map | TU-8, UF-18, UF-20, UF-76 | SRC-2#p22–p24, SRC-2#p29 |
| F-ELEC-7 | Electronics part checks and helpers | UF-01, UF-07, UF-57, UF-58, UF-61 | SRC-2#p22–p23, SRC-2#p28 |
| F-ELEC-8 | Printable build sheet | UF-95 | SRC-2#p31 |

SRC-2#p41–p47 also settles architecture: the C ABI, stateless evaluation, persistent naming,
commands, and the file layout. These describe how, not what, so they become specification `A-` items
rather than features (see §5).

---

## 3. Stages

Each stage lists its goal, its exit check (SRC-14 acceptance and gate), and its issue drafts.
Columns: **ID** · **Title** · **Type** · **Scope** (one line) · **Features** · **Carries** (requirement
IDs) · **Sources** · **Depends on** · **Priority**.

### S0 Foundations: walking skeleton (SRC-14#p2, S)

**Goal:** the Qt shell starts on macOS, Linux and Windows and shows a start screen that asks for a
project type and tool sets. It opens a workspace with tabs, and a box extruded by the C++ core through
the C interface appears in a Dawn viewport.
**Exit:** step 1 of any tutorial (start screen, project type, tool sets; for example SRC-11#step-1,
SRC-9#step-1). The core extrudes through the C interface on all three OSes, in CI. Shell decision
recorded (Q3).

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S0-1 | Build system: vcpkg manifest, CMake presets, core/shell split, GoogleTest | task | Pinned vcpkg baseline; presets mac-arm64, linux-x64, win-x64; `hackcad_core` with no Qt; move core tests from Qt Test to GoogleTest; record the dependency evaluation (CLAUDE.md criteria) for qt6, occt, eigen, googletest | — | NFR licensing | SRC-4#p3–p4, SRC-4#p7, SRC-2#p43 | — | high |
| S0-2 | CI on three OSes | task | GitHub Actions build plus ctest on macOS, Linux and Windows on every push; Clang warnings; ASan/UBSan job | — | — | SRC-4#p7–p8, SRC-14#p7 | S0-1 | high |
| S0-3 | Document store, command log and C interface v0 | feature | Serialisable commands and events (versioned schema), document model (Document, Part, Body, Feature), unbounded undo/redo, C ABI `hc_*` (open, execute, poll events, fetch mesh); contract tests in-process | F-APP-1, F-APP-2 | AP-1 (undo) | SRC-2#p42, SRC-2#p44, SRC-2#p45, SRC-14#p7 | S0-1 | high |
| S0-4 | Kernel adapter over OCCT: profile extrude and tessellation | feature | Adapter (create, boolean, extrude, tessellate); pure `evaluate(inputs, params)` for a box/extrude feature; mesh and edge polylines out; GoogleTest volume, bbox, face/edge counts | F-FEAT-1 | FT-1 (seed) | SRC-4#p3, SRC-2#p43, SRC-2#p57 | S0-1 | high |
| S0-5 | File format v0, autosave and crash replay | feature | `.hackcad` zip (manifest.json, document.json, stable key order, unknown fields kept); `migrate_vN_to_vN+1` framework; autosave every 60 s; reopen replays the command journal after a hard crash | F-APP-1, F-APP-2 | AP-1 | SRC-2#p47, SRC-2#p56 | S0-3 | high |
| S0-6 | Dawn viewport in the Qt window | feature | Native handle to Dawn (Metal, Vulkan, D3D12); draw core meshes and edges; orbit, pan, zoom, hover highlight, click select; minimal view cube | F-VIEW-1 | VW-1 (part) | SRC-4#p6, SRC-2#p41, SRC-3#p5 | S0-3, S0-4 | high |
| S0-7 | Type profiles as data and units per document | feature | Four profile files (units, toolbar groups, library shelves, tool sets, export presets) loaded by the core; space override folder; mm/in per document | F-TYPE-1, F-TYPE-2, F-APP-1 | PT-1, PT-3, AP-3 | SRC-2#p4–p6, SRC-2#p19, SRC-2#p44 | S0-3 | high |
| S0-8 | Start screen and application shell frame | feature | Start screen (type, name, units, Add tool sets, Create); one window with the 12 regions as placeholders; workspace tabs (Model, Assembly, Drawing, CAM, Print rule); tool-set switcher; type chip with Show all tools | F-TYPE-1, F-TYPE-3 | PT-1, TU-1, UF-11 | SRC-3#p2–p5, SRC-2#p34, SRC-2#p23, SRC-11#step-1, SRC-10#step-1 | S0-6, S0-7 | high |
| S0-9 | Qt Test acceptance harness | task | Tutorial-step scripts drive the shell; step-1 scripts for S7 and S8; screenshot capture to an artefact folder (diffing per Q2) | — | — | SRC-14#p1, SRC-14#p7–p8 | S0-8 | high |
| S0-10 | Help › Report a problem | feature | Pure report builder (title, notes, version, OS, GPU/driver, workspace); preview; GitHub sink behind a feedback-sink interface, tested against a fake HTTP server; token in the OS credential store; menu hidden without a token | F-APP-3 | — | SRC-14#p8–p9, SRC-4#p8 | S0-8 | medium |
| S0-11 | iPadOS and WASM smoke builds of the core | task | `HackCADCore.xcframework` and Emscripten builds of the core with its suite in CI (subject to Q4) | — | — | SRC-4#p7, SRC-4#p11 | S0-2, S0-4 | low |

UF Must: UF-11 (S0-8).

### S1 Sketcher (SRC-14#p2, M)

**Goal:** sketch on a plane or face with live constraints, see what is still free, and resolve
conflicts without dead ends.
**Exit:** S7 step 3 (SRC-11#step-3); S8 step 3 without dimensions (SRC-10#step-3); S8 step 10 (ellipse).
Solver property tests with randomised drags pass.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S1-1 | PlaneGCS solver integration | feature | Sketch entities (point, line, arc, circle, ellipse), geometric constraints, solve, DOF count; property tests (convergence, randomised drags, DOF) | F-SKT-3 | SK-3 | SRC-4#p3, SRC-2#p57 | S0-3 | high |
| S1-2 | Sketch attachment to planes and faces | feature | Persistent face ref plus orientation rule; plane follows the face, flagged when it is gone; "Sketch on a plane through this" | F-SKT-1 | SK-1, UF-05 | SRC-2#p44, SRC-2#p23 | S1-1, S0-4 | high |
| S1-3 | Sketch tools I with auto-constraints and regions | feature | Line, arc, circle, rectangle (corner, centred), slot, polygon, ellipse; auto-constraints (Alt skips) with glyphs; closed regions shade | F-SKT-2, F-SKT-3 | SK-2, SK-3 | SRC-5#p18, SRC-2#p39 | S1-1 | high |
| S1-4 | Sketch tools II | feature | Spline, sketch fillet, offset, trim, mirror, sketch pattern | F-SKT-2 | SK-2 | SRC-5#p18 | S1-3 | high |
| S1-5 | Sketch mode and the constraint list | feature | Camera normal to the plane; colour state (blue under, black full, red over); plain-words list with hide/remove; hint-bar filter; Space lists valid constraints | F-SKT-3 | SK-3, SK-7 | SRC-2#p38–p39, SRC-3#p3, SRC-5#p6–p9 | S1-3, S0-6 | high |
| S1-6 | Degrees of freedom made visible | feature | DOF arrows on free geometry; status bar names what is free; Lock position in one step | F-SKT-4 | SK-6 | SRC-2#p38 | S1-5 | high |
| S1-7 | Conflict card | feature | Clash in words; keep new, keep old or make reference; redundant rules dropped with a note; nothing changes until chosen | F-SKT-5 | SK-8 | SRC-2#p39 | S1-5 | high |
| S1-8 | Project and reference model edges | feature | Project edges into a sketch as reference geometry that follows rebuilds | F-SKT-6 | SK-4 | SRC-2#p14 | S1-2 | high |

UF Should: UF-05 (S1-2).

### S2 Parameters and dimensions (SRC-14#p2, M)

**Goal:** every number can be a named value, dimensions read like a drawing, and corners take groups.
**Exit:** S7 steps 2–3 and S8 steps 2–3 with dimensions (SRC-11#step-2, SRC-10#step-2); S2 sketch steps
(missing source, Q1).

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S2-1 | Parameter engine | feature | Names, expressions with mixed units, dependency order; cycles refused with the loop named; deleting a used parameter asks what replaces it | F-PRM-1 | PM-1 | SRC-2#p38, SRC-5#p4–p5 | S0-3 | high |
| S2-2 | Parameters panel and =name fields | feature | =name with autocomplete in any number field; an unknown name creates a parameter; Make parameter; Use one parameter; purple name = value with hover uses | F-PRM-1 | PM-5 | SRC-2#p38, SRC-5#p4 | S2-1, S1-5 | high |
| S2-3 | Parameter scopes and sets | feature | Project, part, printer, material and template scopes (printer and material read-only); copy sets between projects | F-PRM-2 | PM-6 | SRC-2#p38, SRC-5#p5 | S2-1 | high |
| S2-4 | Sketch dimensions | feature | Linear, distance, radius, diameter, arc length; angle previews four candidates; Flip to…; slot dimensions go to the centre line by default | F-SKT-8 | SK-10, UF-23 (dimension half) | SRC-2#p39, SRC-5#p9–p11, SRC-2#p25 | S1-5, S2-1 | high |
| S2-5 | Drafting conventions and Guided/Standard styles | feature | Extension lines, tiered stacking, radius at the centre, equal features dimensioned once; per-user style switch; exports always Standard | F-SKT-8 | SK-11, SK-12 | SRC-2#p40, SRC-5#p11–p13 | S2-4 | high |
| S2-6 | Corners panel | feature | Corner map and badges; grouping presets; Alt-click and Shift-click; Round/Chamfer/Sharp per group; parameter values; too-large radius shows the largest fit | F-SKT-7 | SK-9 | SRC-2#p39, SRC-5#p14–p17 | S2-4 | high |

UF Must: UF-23. Its T-track half (a Footprint that cuts its slot) needs LB-2 and lands in S5-9.

### S3 Features I and history (SRC-14#p2, L)

**Goal:** push-pull solids with live preview, an editable history that shows what each step did, and
edits that do not break downstream features.
**Exit:** S7 steps 4–5 (SRC-11#step-4, #step-5); S8 steps 4 and 9; S5 turned leg (SRC-12#step-6). The
naming corpus rebuilds after an upstream edit. Performance budgets run in CI.
**Order inside the stage:** SRC-14#p6 says to build S3-7 on the evaluator cache before the other
history items.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S3-1 | Feature-graph evaluator | feature | Pure features; input-hash cache; evaluation from the first changed feature; worker threads where a newer job cancels an older one; per-feature error capture | F-HIST-1, F-HIST-2 | PM-2 (base), NFR reliability | SRC-2#p43–p44 | S0-4, S0-3 | high |
| S3-2 | Persistent naming and corpus | feature | Generator-path names; resolver with a geometric-similarity fallback that flags guesses; corpus harness saving tutorial models at each step | F-HIST-2 | PM-3 | SRC-2#p44, SRC-14#p7, SRC-14#p9 | S3-1 | high |
| S3-3 | Push-pull and extrude | feature | Region select; extrude add, cut or intersect; direct face push records a feature; "Select the matching one too?" | F-FEAT-1 | FT-1, UF-30 | SRC-2#p10 UC-01, SRC-2#p25, SRC-7#step-7 | S3-1, S1-3 | high |
| S3-4 | Revolve, sweep and loft | feature | Three feature types with add, cut and intersect; GoogleTest goldens | F-FEAT-1 | FT-1 | SRC-2#p16, SRC-12#step-6 | S3-3 | high |
| S3-5 | Live ghost preview | feature | Coarse preview jobs against cached parents; distance field follows the drag; typed values; dragging into the body switches to cut; red ghost with a reason | F-FEAT-2 | FT-4 | SRC-2#p44, SRC-3#p6, SRC-2#p35 | S3-3, S0-6 | high |
| S3-6 | History timeline | feature | Rollback bar, reorder, suppress; failed features red with a coach link; blue dot for partly free sketches; recovery from a failed rebuild | F-HIST-1, F-HIST-2 | PM-2 | SRC-3#p5, SRC-2#p9 UC-10, SRC-2#p38 | S3-1 | high |
| S3-7 | Step pictures and Split view | feature | Off-screen 3/4 render per changed step cached by input hash; orange change, red failed, later steps grey; hover preview lower right; Split view (V) with linked cameras | F-HIST-3 | UF-111 | SRC-2#p33, SRC-2#p44, SRC-14#p6 | S3-6, S0-6 | high |
| S3-8 | Editing an earlier step | feature | Amber "Editing step N of M" banner with Back to latest; Used by strip with chips; red chip with a one-line reason; sketch edits never blocked; right-click face ▸ Edit list | F-HIST-4 | UF-81, UF-83, UF-86, UF-82 | SRC-2#p30, SRC-13#p5 | S3-7 | high |
| S3-9 | Final result while sketching | feature | Result / At this step toggle; background rebuild on drag pause (~150 ms) and typed values; dashed previous outline; On-release fallback with a hint | F-HIST-5 | UF-84, UF-85 | SRC-2#p30, SRC-13#p7, SRC-14#p10 | S3-7, S3-5 | high |
| S3-10 | Labelled bottom view | feature | "Bottom (flipped on X)" label, front/back marker, ghosted top features | F-VIEW-1 | UF-25 | SRC-2#p25, SRC-7 | S0-6 | high |
| S3-11 | Project from part by named feature | feature | Project ▸ From part lists the part's named features in a menu | F-SKT-6 | UF-42 | SRC-2#p26, SRC-8#step-4 | S1-8 | medium |
| S3-12 | Picture toolbar | feature | Show/Hide pictures (expanded with guided mode, compact with hover); one-time collapse offer; tool pictures from the reference-guide renderer (Q2) | F-TYPE-5 | UF-109, UF-110 | SRC-2#p33, SRC-14#p10 | S0-8 | medium |
| S3-13 | Performance benchmarks in CI | task | Feature preview under 100 ms, 50-feature rebuild under 1 s, sketch solve under 16 ms for 200 entities; a regression over 10% fails the build | — | NFR | SRC-2#p56, SRC-14#p7 | S3-5, S1-1 | medium |

UF Must: UF-25, UF-81, UF-83, UF-84, UF-85, UF-86, UF-111. Should: UF-30, UF-42, UF-82, UF-109, UF-110.
These move to S16 first if the stage runs long (SRC-14#p10).

### S4 Features II (SRC-14#p2, L)

**Goal:** a complete set of part-modelling tools for printed and machined parts.
**Exit:** S7 steps 6–11; S8 steps 5–7 and 11 (SRC-10#step-5 to #step-7); S6 case steps.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S4-1 | Fillet and chamfer with edge groups | feature | Groups A/B/C with per-group values and Same as; chamfer by equal, two distances or distance + angle; tangent chain; Inside corners pick; smooth blend; kernel-failure fallback suggestion | F-FEAT-3 | FT-2, FT-5 | SRC-2#p39, SRC-2#p60, SRC-10#step-5, SRC-8#step-6 | S3-2 | high |
| S4-2 | Shell and draft | feature | Shell with open faces, wall, and layers (outer + liner, gap, joining ribs); draft | F-FEAT-4 | FT-2 | SRC-10#step-6 | S3-2 | high |
| S4-3 | Hole and thread | feature | Simple, counterbore, countersink, tapped, heat-set insert, slot; cosmetic and modelled thread | F-FEAT-5 | FT-2 | SRC-2#p16, SRC-8#step-6 | S3-2, S2-3 | high |
| S4-4 | Patterns, mirror and multi-body | feature | Linear (2 directions), circular, mirror; merge into one body; plain mirror plus "Make this an idler end"; mirror tooltip text | F-FEAT-6 | FT-3, UF-13, UF-35 | SRC-2#p24, SRC-2#p26, SRC-11#step-5 | S3-2 | high |
| S4-5 | Split body and two-part enclosure | feature | Split on a plane with alignment pins, dovetails or screw bosses; guided shell → split → lip | F-FEAT-7, F-FEAT-4 | P3-2, UF-59 | SRC-2#p7, SRC-2#p28 | S4-2 | high |
| S4-6 | Fits on features | feature | Clearance, running and press fits read from printer and material parameters; magnified gap section; Test fit result saved to the printer profile | F-FEAT-8 | TU-3, UF-16 | SRC-2#p21, SRC-2#p24 | S2-3, S4-3 | high |
| S4-7 | Conditional features | feature | Only when (a yes/no parameter); Condition row on every feature panel; greyed in History with the condition on hover | F-PRM-4 | TU-4, UF-68 | SRC-2#p21, SRC-2#p29, SRC-11 | S3-6, S2-1 | medium |
| S4-8 | Edge profile | feature | Any sketched profile swept along picked edges as a cut, join or new body | F-FEAT-9 | TU-5, UF-67 | SRC-2#p29, SRC-11#step-4, SRC-11#step-6 | S3-4 | high |

UF Must: UF-13, UF-67. Should: UF-16, UF-59, UF-68. Could: UF-35.

### S5 3D print type → release 0.1 (SRC-14#p3, L)

**Goal:** a member designs, colours and exports a multicolour print that opens in their slicer.
**Exit:** S7 steps 12–15; S8 steps 21–23; S6 steps 20–21. **Gate:** a member prints a multicolour
part; release 0.1 (Q7).

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S5-1 | Printer profiles and bed check | feature | Prusa and Bambu Lab profiles (build volume, slots, clearance defaults as printer.* parameters); bodies larger than the bed are flagged | F-PRT-1 | P3-3 | SRC-2#p7, SRC-2#p49, SRC-2#p61 | S2-3 | high |
| S5-2 | Colour and filament slot per body and face | feature | Body and face appearance; slot mapping; swatches in the body's right-click menu | F-PRT-2 | P3-1, UF-78 | SRC-2#p7, SRC-2#p29 | S0-3 | high |
| S5-3 | Print tab: orient, supports, packing | feature | Print tab appears by rule; orient candidates side by side with finish and supports; support check; plate packing by quantity | F-PRT-3, F-TYPE-3 | P3-1, TU-1, UF-62 | SRC-2#p21, SRC-2#p28 | S5-1, S5-2 | high |
| S5-4 | STL export | feature | Per body or merged; draft/normal/fine tolerance presets; units; watertight/manifold conformance tests | F-XCH-1 | EX-1 (STL) | SRC-2#p51, SRC-2#p58 | S3-1 | high |
| S5-5 | 3MF export with plates and colours | feature | lib3mf writer with per-body colour and filament slots for PrusaSlicer and Bambu Studio, and plate placement | F-XCH-2 | EX-3, P3-1 | SRC-2#p51, SRC-4#p4 | S5-2, S5-4 | high |
| S5-6 | STEP import/export and mesh references | feature | STEP parts and assemblies in and out; STL/OBJ/3MF meshes imported as reference bodies | F-XCH-3 | EX-2 | SRC-2#p18 | S3-1 | high |
| S5-7 | Design tables, variants and batch export | feature | Variant table; clicking a row animates to it; row thumbnails; batch 3MF/STL with name patterns; insert-parameter buttons | F-PRM-3 | PM-4, MX-8, UF-69, UF-71 | SRC-2#p21, SRC-2#p29, SRC-11 | S2-1, S5-5 | medium |
| S5-8 | Library model and Library rail | feature | Templates as parametric parts with a size table, connectors, footprint feature set and metadata; shelves per profile; search; starter 3D-print set (fasteners, inserts) | F-LIB-1 | LB-1, TU-1 (shelves) | SRC-2#p47–p50 | S0-7, S2-3 | high |
| S5-9 | Insert as Reference, Part or Footprint | feature | Drag onto a face with snap connectors; joint proposal stub (fastened); footprint cuts into the host; ref excluded from BOM and exports; T-track Footprint | F-LIB-2 | LB-2, UF-23 (T-track half) | SRC-2#p10 UC-03, SRC-2#p50, SRC-2#p25 | S5-8, S3-3 | high |
| S5-10 | Release 0.1 builds | task | Unsigned CI artefacts for the three OSes (installers come in S16), per Q7 | — | — | SRC-14#p2 | S0-2 | medium |

UF Should: UF-62, UF-69. Could: UF-71, UF-78.

### S6 Library and sharing (SRC-14#p3, M)

**Goal:** members share templates and sample projects, reuse sketches, and see references clearly.
**Exit:** S7 step 16; S8 step 24.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S6-1 | Space, user and built-in libraries | feature | Network-drive space library curated by the admin; read-only built-in; user library and promotion; data-only templates | F-LIB-3 | LB-3, NFR security | SRC-2#p50, SRC-2#p57 | S5-8 | medium |
| S6-2 | Publish a part as a template | feature | Choose the exposed parameters and lock the rest; owner and Suggest change; Gridfinity parameter set shipped | F-LIB-3 | LB-3, UF-70, UF-72 | SRC-2#p18, SRC-2#p29, SRC-11 | S6-1, S2-3 | medium |
| S6-3 | Start-screen gallery and recent files | feature | Sample-project gallery; publish a project as a sample; recent files; starter templates | F-LIB-3, F-APP-1 | LB-3 | SRC-2#p18, SRC-2#p37 | S6-1, S0-8 | medium |
| S6-4 | Sketches panel and Copy | feature | Every sketch with thumbnail, part, use count and filters; Use as Copy placed by face plus anchor, then dragged, rotated in 90° steps or mirrored | F-SKT-10 | UF-87, UF-88 | SRC-2#p30, SRC-13#p8 | S3-7 | medium |
| S6-5 | Reference overlays | feature | "Add to this sketch" vs "Show as reference" with a drop chooser; violet dashed REF; snap and constrain to REF; Copy into sketch | F-SKT-10 | UF-108 | SRC-2#p33 | S6-4 | high |
| S6-6 | Status block | feature | Collapsible lower-right block: count pill; references, free parts and see-through state | F-VIEW-5 | UF-112 | SRC-2#p33 | S6-5 | medium |
| S6-7 | Hint bar and error coach | feature | Next step in one sentence; error coach messages; contextual hints | F-APP-4 | AP-2 (hints) | SRC-3#p5–p6 | S3-6 | high |
| S6-8 | Machine references, ghost cut and mode chip | feature | HackPGH machines as reference bodies with travel envelopes; ghost cut while dragging; mode chip on the tree row | F-LIB-2 | UF-04, UF-06 | SRC-2#p23, SRC-9#step-3 | S5-9 | medium |

UF Must: UF-108. Should: UF-04, UF-06, UF-70, UF-87, UF-88, UF-112. Could: UF-72.

### S7 Drawings (SRC-14#p3, M)

**Goal:** a part becomes a true-scale sheet with views, dimensions and hole callouts, exported as PDF,
DXF or SVG.
**Exit:** S4 step 17; S3 drawing steps; S5 plans (sheet part only).

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S7-1 | Drawing sheets with projected views | feature | Sheet sizes; first or third angle; front, top, right and iso views with engine hidden lines; title block from properties; live update | F-DRW-1 | VW-2 | SRC-2#p11 UC-05, SRC-2#p37 | S3-1 | high |
| S7-2 | Sheet dimensions | feature | Click edges to dimension; import model dimensions in one click; always Standard style | F-DRW-1 | VW-2 | SRC-2#p11, SRC-2#p40 | S7-1, S2-5 | high |
| S7-3 | Section views in the viewport and on sheets | feature | 3D section view; section and detail views on sheets; suggest a section for hidden depths | F-VIEW-3, F-DRW-2 | VW-1, UF-36 | SRC-2#p18, SRC-2#p26 | S7-1 | high |
| S7-4 | PDF export | feature | Sheet as vector SVG then PDF; true scale; multi-page; embedded fonts; scale conformance test | F-XCH-4 | EX-1 (PDF) | SRC-2#p51, SRC-2#p58 | S7-1 | high |
| S7-5 | DXF and SVG export | feature | Own R12/2000 DXF and mm-unit SVG writers for faces, sketches and sheets; true arcs; layer and stroke per operation; HackPGH laser profile | F-XCH-4 | EX-1, UF-09 | SRC-2#p51, SRC-2#p9 UC-07, SRC-2#p23 | S1-3 | high |
| S7-6 | Hole tables and thread callouts | feature | Automatic hole table; thread callouts from hole features | F-DRW-3 | MC-3 (drawings) | SRC-2#p8, SRC-2#p20 | S7-2, S4-3 | high |

UF Could: UF-09, UF-36, UF-54 (UF-54 is placed with the turning template in S8-7).

### S8 Woodworking type (SRC-14#p3, L)

**Goal:** a woodworker goes from stock to joinery to a printed plan and cut list.
**Exit:** S3 steps 1–10 (SRC-7); all of S5 (SRC-12); S1 base and drawers (SRC-9#step-4 to #step-6).
**Gate:** the shop builds from a plan.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S8-1 | Lumber and sheet-goods stock library | feature | Nominal and actual sizes, editable; Use this stock and double-click; Set as project stock; Mill to | F-WOOD-1 | WW-1, UF-28 | SRC-2#p6, SRC-7#step-2, SRC-9#step-4 | S5-8 | high |
| S8-2 | Cut from stock with grain | feature | Parts keep stock, grain and cuts; live grain arrow; options named by edge; kerf and grain defaults from the saw profile | F-WOOD-2 | WW-2, UF-08, UF-29 | SRC-2#p6, SRC-7#step-3 | S8-1, S3-3 | high |
| S8-3 | Process per part | feature | Process chip on every body; ref bodies excluded from BOM and exports; exports grouped by process | F-FAB-1 | MX-1, TU-2 | SRC-2#p13, SRC-2#p21, SRC-2#p45 | S5-9 | high |
| S8-4 | Joinery | feature | Dado, rabbet, mortise and tenon, dowel, pocket hole, box joint change both parts; lengthened parts highlighted with +1 in tenon in the cut list | F-WOOD-3 | WW-3, UF-49 | SRC-2#p19, SRC-2#p27 | S8-2 | high |
| S8-5 | Cabinet, drawers and panel glue-up | feature | Cabinet from outside size, with a list of the panels it made (Edit joint/Edit panel); drawers with thumbnails and section hover; panel from boards with end-grain preview; mill-to thickness | F-WOOD-4 | TU-9, UF-02, UF-03, UF-51 | SRC-9#step-5, SRC-9#step-6, SRC-2#p22 | S8-4 | high |
| S8-6 | Test fit and exploded build order | feature | Gap and interference report; build-order exploded view | F-WOOD-8 | WW-4 | SRC-2#p6, SRC-2#p11 UC-11 | S8-4 | high |
| S8-7 | Turning profile and 1:1 template | feature | Turning profile with centre line and mirrored ghost; Keep square above at a station; Revolve leg; tiled 1:1 template with check square and Actual-size warning | F-WOOD-5 | MX-9, UF-48, UF-50, UF-54 | SRC-12#step-5 to #step-7, SRC-2#p27 | S3-4, S7-4 | high |
| S8-8 | Decoration and inlay | feature | SVG/DXF import; emboss, deboss, engraved text; measurement scales with fence preset; inlay with fit presets and a minimum-radius hint | F-FEAT-11, F-WOOD-6, F-SKT-9 | MX-4, UF-31, UF-52, SK-5 (text) | SRC-2#p20, SRC-2#p25, SRC-2#p27 | S3-3, S7-5 | high |
| S8-9 | Cut list, board feet and lumber order | feature | Cut list with sheet count; board-foot estimate; lumber order with waste factor by grade; sheet layout; CSV | F-WOOD-7 | WW-5, WW-6, TU-9, UF-53 | SRC-2#p6, SRC-2#p19, SRC-2#p51 | S8-2 | high |
| S8-10 | Printed plans | feature | Letter/Tabloid; overview, one page per part with fractional dimensions, cut list, optional 1:1 templates | F-WOOD-7 | WW-5 | SRC-2#p6, SRC-2#p11 UC-11 | S8-9, S7-4 | high |
| S8-11 | Router plates library and Measure from my plate | feature | Router bases and insert plates by model; a helper to measure your own plate | F-LIB-1 | UF-24 | SRC-2#p25, SRC-7 | S5-8 | high |

UF Must: UF-02, UF-24, UF-48. Should: UF-03, UF-28, UF-29, UF-31, UF-49–52. Could: UF-08, UF-53.

### S9 Machining type → release 0.2 (SRC-14#p3, M)

**Goal:** a machinist dimensions a plate with toleranced holes and taps for the shop.
**Exit:** S4 steps 1–11 (SRC-8). **Gate:** release 0.2.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S9-1 | Metal stock library | feature | Flat bar, plate, round, square, tube, angle; imperial and metric | F-MACH-1 | MC-1 | SRC-2#p8, SRC-2#p49 | S8-1 | high |
| S9-2 | Tolerances and ISO 286 fit picker | feature | ± or limits on any dimension; H7/g6 picker on holes and shafts | F-MACH-2 | MC-2 | SRC-2#p8, SRC-8#step-6 | S2-4, S4-3 | high |
| S9-3 | Hole wizard thread standards | feature | UNC, UNF, metric tapped holes; counterbore and countersink standards; feeds hole tables | F-MACH-3 | MC-3 | SRC-2#p8 | S4-3, S7-6 | high |
| S9-4 | GD&T basics and mark as machined | feature | Datum labels, general tolerance block, basic GD&T symbols; Mark as machined on faces | F-DRW-4, F-MACH-4 | MC-4 | SRC-2#p8, SRC-8#step-6 | S9-2, S7-2 | medium |
| S9-5 | Casting I: pattern, states and shrink | feature | Make pattern; Finished · Pattern · As-cast switch with colours; pattern edits blocked with a pointer; shrink from a sourced material list; mirrored-copy warning; casting title block | F-MACH-5 | MX-11, TU-10, UF-38, UF-40, UF-44, UF-46 | SRC-8#step-7 onward, SRC-2#p26–p27 | S9-4, S4-4 | low |
| S9-6 | Casting II: draft, core and machining allowance | feature | Draft check with colour explanations and lift animation; core check defaulting to drill-later under Ø20; machining allowance | F-MACH-5 | TU-10, UF-39, UF-41 | SRC-2#p26 | S9-5, S4-2 | low |

UF Must: UF-38, UF-39 (casting is cut line 2, SRC-14#p9). Should: UF-40, UF-41, UF-44. Could: UF-46.

### S10 CAM 2.5D (SRC-14#p3, L)

**Goal:** a two-sided router job set up, simulated and posted safely.
**Exit:** S3 CAM steps (SRC-7); S4 steps 12–13. **Gate:** the router table is milled on two sides.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S10-1 | CAM model: machines, jobs, setups, zero | feature | Machine, Job, Setup and Operation entities; CAM tab; stock margin; zero marker on the stock with a one-line glossary | F-CAM-1 | CM-1, UF-26 | SRC-2#p33, SRC-2#p55–p56, SRC-2#p25 | S0-3, S8-3 | high |
| S10-2 | Tool library, feeds and speeds | feature | Space bits with recommendation and reason; Gentle/Normal/Fast presets showing the numbers; substitution shows its consequence; renumber tools | F-CAM-3 | CM-5, CM-6, UF-32, UF-33, UF-37 | SRC-2#p34, SRC-2#p25–p26 | S10-1 | high |
| S10-3 | Pocket and contour with tabs | feature | Machining intent on features (tool, depth, side); Clipper2 offsets; regenerate in under 2 s after an edit | F-CAM-2 | CM-2, MX-2 | SRC-2#p45, SRC-2#p55, SRC-4#p4 | S10-2 | high |
| S10-4 | Drill, countersink, engrave, V-carve, facing | feature | Remaining 2.5D operations; operation names with explanations; hole types pick their operations | F-CAM-2 | CM-2, UF-45 | SRC-2#p33, SRC-2#p27 | S10-3, S9-3 | high |
| S10-5 | Two-sided setups with registration pins | feature | Flip axis and pins; flip animation and pin-alignment check; flip direction on the setup sheet; per-side DXF/SVG with depth layers | F-CAM-1 | CM-1, MX-3, UF-27 | SRC-2#p20, SRC-2#p25 | S10-3, S7-5 | high |
| S10-6 | Toolpath and stock simulation | feature | GPU height-field playback at 60 fps; run-time estimate; warnings; clamp contact check on the as-cast shape | F-CAM-4 | CM-7, UF-43 | SRC-2#p55, SRC-2#p26 | S10-3, S0-6 | high |
| S10-7 | Safe G-code post | feature | Generic RS-274 with dialect templates; commented header; posting blocked on simulation errors; dry run on by default for a first job; setup sheet | F-CAM-5 | CM-8, UF-34 | SRC-2#p55, SRC-2#p26, SRC-14#p9 | S10-6 | high |
| S10-8 | Machine setup wizard and air cut | feature | Unknown-spec machine: travel, maximum feeds, spindle range; generated air-cut test; save to the space library | F-CAM-6 | (UC-19) | SRC-2#p10 UC-19, SRC-2#p55 | S10-7 | medium |

UF Must: UF-26, UF-27. Should: UF-32, UF-33, UF-34, UF-43. Could: UF-37, UF-45.

### S11 CAM relief and PCB → release 0.3 (SRC-14#p3, M)

**Goal:** carve a relief from a depth map, and mill a double-sided PCB.
**Exit:** S6 step 22; relief demo. **Gate:** release 0.3.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S11-1 | Depth-map height fields | feature | Grayscale import as a height field (size, depth, base, polarity, smoothing); depth map from models and meshes | F-CAM-7 | CM-3 | SRC-2#p34, SRC-2#p56 | S10-1 | medium |
| S11-2 | Relief roughing and finishing | feature | Rough with a flat tool, finish with a ball or tapered ball nose (OpenCAMLib, evaluated first); background and cancellable; 300 mm at 0.1 mm in under 60 s | F-CAM-7 | CM-4 | SRC-2#p42, SRC-2#p55 | S11-1, S10-6 | medium |
| S11-3 | PCB isolation, drill and outline toolpaths | feature | From copper layers (imported SVG/DXF until boards exist, Q6); flip setup with pins for double-sided boards; SVG/DXF layer fallback | F-CAM-8 | EL-3 | SRC-2#p7, SRC-2#p20, SRC-2#p10 UC-18 | S10-5 | high |
| S11-4 | Probe or manual Z-touch height mapping | feature | Machine profile records probe support; manual Z-touch fallback | F-CAM-6 | UF-63 | SRC-2#p28 | S11-3 | medium |

UF Should: UF-63. Relief (S11-1, S11-2) is cut line 3.

### S12 Assemblies (SRC-14#p4, L)

**Goal:** large mixed-process assemblies with joints, positioned parts and shared interface sketches.
**Exit:** S1 assembly; S4 step 14; S6 steps 19 and 23.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S12-1 | Instances and sub-assemblies at scale | feature | Instances hold a transform and a source; sub-assemblies; instanced and LOD rendering so 500+ parts stay interactive | F-ASM-1 | AS-1, MX-5 | SRC-2#p44, SRC-2#p20 | S5-9, S0-6 | high |
| S12-2 | Joint solver and joints | feature | Rigid-body solver; fastened, revolute, slider, cylindrical, planar, ball; joint proposals from connectors; Make it move; a mount shown as its own History feature | F-ASM-2 | AS-2, UF-17, UF-77 | SRC-2#p10 UC-03, SRC-2#p24, SRC-2#p29 | S12-1 | high |
| S12-3 | Explode, interference and BOM by process | feature | Exploded views; interference check; BOM grouped by process; filter the tree by process chip | F-ASM-3 | AS-3, UF-66 | SRC-2#p17, SRC-2#p29 | S12-2, S8-3 | medium |
| S12-4 | Part positioning constraints | feature | Centre on, concentric, distance, align, equal spacing, symmetric, angle, lock, solved by PlaneGCS as rigid bodies; Placed / Partly placed / Free | F-ASM-4 | UF-105 | SRC-2#p32, SRC-2#p45 | S12-1, S1-1 | high |
| S12-5 | Linked and interface sketches | feature | Linked instance with link chip, "affects N parts" banner and Unlink; cycles refused with a reason; interface sketch owned by a joint (one part adds, the other cuts, with a fit per side) | F-SKT-11 | UF-89, UF-90 | SRC-2#p31, SRC-2#p45 | S6-4, S12-2, S4-6 | high |
| S12-6 | Display modes and see-through occluders | feature | Shaded, shaded with edges, wireframe, x-ray; parts in front of the selection drawn see-through and reported in the status block | F-VIEW-2, F-VIEW-4 | VW-3, UF-80 | SRC-2#p18, SRC-2#p30, SRC-3#p6 | S12-1, S6-6 | high |

UF Must: UF-90, UF-105. Should: UF-17, UF-77, UF-80, UF-89. Could: UF-66.

### S13 Mechanisms (SRC-14#p4, L)

**Goal:** gears, belts and linkages that move, can be studied, and are checked for collisions.
**Exit:** S2 belt and gear steps (Q1); S4 step 15; S8 steps 12–17 (SRC-10).

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S13-1 | Links and motor drive | feature | Gear, belt, lead screw and rack links between joints; motor drive on a joint | F-MOT-1 | AS-2 (links) | SRC-2#p17 | S12-2 | high |
| S13-2 | Gear pair generator | feature | Ratio first; Fine/Medium/Coarse tooth size with a printable minimum; More for module, pressure angle and backlash; creates the joints and link; Drive this gear adds motor, bore and slots | F-MOT-1 | UF-10, UF-12, UF-15 | SRC-2#p9 UC-09, SRC-2#p23–p24 | S13-1 | high |
| S13-3 | Belt and pulley | feature | GT2 belt and pulleys with belt-length calculation; snap a motor to a rail end with Belt side and a draggable offset | F-MOT-1 | EL-6, UF-14 | SRC-2#p20, SRC-2#p24, SRC-2#p9 UC-14 | S13-1 | high |
| S13-4 | Drag-to-test and motion studies | feature | Drag free joints; study over one input cycle with plots, collision check and re-run after a parameter change; scrubber; Test full travel; button-press check | F-MOT-2 | AS-4, TU-7, UF-19, UF-65, UF-75 | SRC-2#p17, SRC-2#p22, SRC-2#p24, SRC-2#p29 | S13-1 | medium |
| S13-5 | Linkage sketch and Make links | feature | Linkage tool with a live type check and swing angle; Suggest lengths; Make links creates bars with pin holes on separate layers | F-MOT-3 | TU-6, UF-73 | SRC-2#p22, SRC-2#p29, SRC-10 | S13-4, S1-3 | medium |
| S13-6 | Mirror mechanism, cams, bevel and worm gears | feature | One command copies bodies, joints and drive with a shared input; cam, bevel and worm generators | F-MOT-3 | MX-6, UF-74 | SRC-2#p20, SRC-2#p29 | S13-5, S13-2 | high |
| S13-7 | Spring and lift hardware check | feature | Mechanism dialog shows the moving part's weight live against the spring range (green, amber, red) and suggests a model | F-MOT-4 | UF-47 | SRC-2#p27, SRC-12 | S13-1 | high |

UF Must: UF-10, UF-12, UF-47, UF-73, UF-74. Should: UF-14, UF-15, UF-19, UF-75. Could: UF-65. Linkage and
Make links are cut line 5 (UF-73 and UF-74 stay Musts if they are kept).

### S14a Electronics I (SRC-14#p4, L)

**Goal:** a breadboard designed in HackCAD is promoted to a board and milled; KiCad boards link in;
enclosures fit around boards.
**Exit:** S6 board steps (SRC-6#step-2 to #step-7); S1 wiring; S2 electronics (Q1); S8 steps 19–20.
**Gate:** a breadboard is promoted and milled.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S14a-1 | Project netlist | feature | Nets, pins and part ratings, one per project; JSON export of netlist, proto layout and ratings for HackBench | F-ELEC-3 | UF-92 (netlist) | SRC-2#p44, SRC-2#p46, SRC-14#p7 | S0-3 | high |
| S14a-2 | KiCad board link | feature | Parse `.kicad_pcb` (outline, holes, component bodies, connectors) or STEP; link by path and content hash; reload with persistent IDs (current and previous KiCad major) | F-ELEC-1 | EL-1 | SRC-2#p7, SRC-2#p44, SRC-2#p60 | S5-6, S3-2 | high |
| S14a-3 | In-app 1–2 layer board | feature | Outline, top/bottom copper, silk and drill layers; footprints from the library; pads, vias, manual traces; width and clearance from the milling bit and depth | F-ELEC-2 | EL-2, UF-101 | SRC-2#p7, SRC-2#p32, SRC-6#step-3 | S14a-1, S5-9 | high |
| S14a-4 | Route assist | feature | One net at a time with push-and-shove; pre-routed controller template; complex boards point to KiCad | F-ELEC-2 | UF-56 | SRC-2#p28, SRC-6#step-7 | S14a-3 | high |
| S14a-5 | Proto boards | feature | Breadboard, perfboard, stripboard, bus pattern with a connectivity map; place on the 0.1 in grid with hole glow, lead stretch, short warning; Wire tool, solder bridges, strip cuts, underside view, airwires | F-ELEC-3 | UF-92, UF-93, UF-94 | SRC-2#p7, SRC-2#p31 | S14a-1 | high |
| S14a-6 | Board · Breadboard · Schematic switcher | feature | Views over one netlist with cross-highlight; airwires and extra-connection markers show differences | F-ELEC-3 | UF-98 | SRC-2#p31 | S14a-5, S14a-3 | high |
| S14a-7 | Promote and jumpers | feature | Promote a breadboard to a milled board or perfboard (rails become named nets; size, sides, machine and bit, parts side, priority in one dialog); Make jumper / Make trace; jumpers flow to drill, BOM and build sheet | F-ELEC-4, F-ELEC-2 | UF-100, UF-104 | SRC-2#p7, SRC-2#p32 | S14a-6, S11-3 | high |
| S14a-8 | Enclosure from board and Place from case | feature | Shell with standoffs, port cutouts and lid; ghost case outline while placing; Place from case with drive direction; live button stack-up section; finger notch | F-ELEC-5 | EL-5, UF-55, UF-60, UF-64, UF-107 | SRC-2#p8, SRC-2#p28, SRC-2#p32, SRC-2#p9 UC-04 | S14a-3, S12-4, S4-5 | high |
| S14a-9 | Wiring list and pin map | feature | Wiring list with lengths; Pin map with presets and an ADC added for analog parts; Arduino header export; paste a pin list; wires as thin lines; firmware choice for machine configs | F-ELEC-6 | TU-8, UF-18, UF-20, UF-76 | SRC-2#p22–p24, SRC-2#p29, SRC-6#step-6 | S14a-1 | high |
| S14a-10 | Electronics safety checks | feature | E-stop safety rule flagged by Design check; battery-pocket checklist; cables as reference parts with a bend radius and a cable-path check | F-ELEC-7 | UF-01, UF-58, UF-61 | SRC-2#p22, SRC-2#p28 | S14a-9, S12-1 | high |
| S14a-11 | Display offsets and board from photo | feature | Display parts carry the active-area offset; Measure my display; trace a phone photo over a ruler, then type the true size | F-ELEC-7 | UF-57, UF-07 | SRC-2#p23, SRC-2#p28 | S14a-3 | high |
| S14a-12 | Auto-placement spike | spike | Placement on the tutorial boards from the breadboard arrangement, measured to inform S14b-1 | F-ELEC-4 | — | SRC-14#p10, SRC-2#p61 | S14a-7 | medium |

UF Must: UF-01, UF-18, UF-55–57, UF-92–94, UF-98, UF-100, UF-101, UF-104, UF-107. Should: UF-07, UF-20,
UF-58, UF-60, UF-61, UF-76. Could: UF-64.

### S14b Electronics II (SRC-14#p4, M)

**Goal:** promoted boards lay themselves out and re-route live; every board can be seen as a breadboard
or schematic and printed as a build sheet.
**Exit:** S6 board steps; proto-board tutorial (missing source, Q1). **Gate:** the "Rover" is built on a
KiCad board (no source describes it, Q1).

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S14b-1 | Auto layout | feature | Placement then single-sided grid-maze routing with jumper fallback; moves only free parts and free directions; on promotion and on demand; result card | F-ELEC-4 | UF-102, UF-106 | SRC-2#p32, SRC-2#p44 | S14a-12, S12-4 | high |
| S14b-2 | Live re-routing and overlap fixes | feature | Traces rubber-band and re-route as parts move; locked traces stay; different-net overlaps turn red with three fixes; CAM posting blocked until clear | F-ELEC-4 | UF-103 | SRC-2#p32 | S14b-1, S10-7 | high |
| S14b-3 | Show as breadboard and schematic view | feature | Breadboard picture generated from any board's netlist; schematic generated from the netlist (ANSI or IEC) with cross-highlight | F-ELEC-3 | UF-96, UF-99 | SRC-2#p31–p32 | S14a-6 | medium |
| S14b-4 | Printable build sheet | feature | 1:1 top, mirrored underside, jumper list, strip-cut list, assembly order | F-ELEC-8 | UF-95 | SRC-2#p31 | S14a-7, S7-4 | medium |

UF Must: UF-102, UF-103, UF-106. Should: UF-95, UF-96, UF-99.

### S15 Appearance and print features (SRC-14#p4, M)

**Goal:** realistic material previews, and the print features S6 and S8 need.
**Exit:** S5 preview; S8 step 8 (spring) and step 18.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S15-1 | Appearance materials | feature | Wood species, metals, translucent and emissive previews; Show print colours / Show materials toggle | F-VIEW-6 | MX-10, UF-79 | SRC-2#p21, SRC-2#p30 | S5-2, S0-6 | medium |
| S15-2 | Snap fits and living hinges | feature | Parametric snap-fit and living-hinge features | F-FEAT-12 | MX-7 | SRC-2#p21 | S4-5 | medium |
| S15-3 | Diffusers and split shell with lip | feature | Light diffuser feature for translucent prints; lip on split shells | F-FEAT-12 | MX-7 | SRC-2#p21, SRC-10 | S4-5 | medium |

UF Could: UF-79. This stage is cut line 4, except S15-3 (S8 needs diffusers, SRC-14#p9).

### S16 Beta to 1.0 (SRC-14#p4, S)

**Goal:** installable, teachable and fast on the hardware floor.
**Exit:** all eight tutorials end to end on three OSes. **Gate:** SRC-2#p3 metrics met; release 1.0.

| ID | Title | Type | Scope | Features | Carries | Sources | Depends on | Priority |
|---|---|---|---|---|---|---|---|---|
| S16-1 | Installers and signed packages | feature | Signed MSIX/installer plus winget; universal macOS app; AppImage, Flatpak, .deb; signed library and update packages | F-APP-5 | NFR platforms, security | SRC-2#p56–p57, SRC-4#p10 | S0-2 | high |
| S16-2 | Built-in 10-minute tutorial per type | feature | Interactive in-app tutorial | F-APP-4 | AP-2 | SRC-2#p2, SRC-2#p18, SRC-3 (Tutorial) | S6-7 | high |
| S16-3 | Guided mode polish | feature | On by default for new users; step cards; fades with confidence; animated eccentric-spacer hint; idler tension note | F-TYPE-4, F-APP-4 | PT-2, UF-21, UF-22 | SRC-2#p19, SRC-2#p24, SRC-3#p1 | S16-2 | high |
| S16-4 | Performance budgets on the hardware floor | task | Startup under 3 s; viewport 60 fps at 500k triangles with LOD; budgets green on an 8 GB integrated-GPU machine | F-APP-5 | NFR | SRC-2#p56 | S3-13 | high |
| S16-5 | Accessibility and localisation | feature | Full keyboard; UI scaling 100–200%; colour-blind-safe constraint colours; screen-reader labels; strings externalised | F-APP-5 | NFR | SRC-2#p57 | S0-8 | high |
| S16-6 | Eight tutorials end to end | task | Complete acceptance scripts for every tutorial on three OSes; documents reconciled as built | — | — | SRC-14#p1, SRC-14#p4 | all of S0–S15 | high |

UF Could: UF-21, UF-22.

### S17 First iPad slice (deferred, after 1.0)

This stage gets no drafts. It is a SwiftUI app over `HackCADCore.xcframework` for one user group, whose
scope is set after 1.0 (SRC-14#p4, SRC-4#p9). Which slice goes first is open (Bins, Wood or Enclosure,
SRC-4#p11). It needs S0-11.

### S18 Web version (deferred, after 1.0)

This stage gets no drafts. The core is compiled to WASM with browser WebGPU and a small TypeScript UI,
and accepts S7 end to end in Chrome, Firefox and Safari (SRC-14#p5).

### Not planned (post-1.0 backlog, from the sources)

- V1.1: UF-91 sketch library, UF-97 electrical checks, and the export half of UF-96 (SRC-14#p6–p7).
- HackBench, a separate web app (SRC-14#p7).
- EL-4 is Won't (SRC-2#p20).
- The sources allocate SK-5 (equation curves), FT-6 (Bend) and CM-9–11 to no iteration (Q5).

**Totals:** 18 active stages (S0–S16, with S14 split into S14a and S14b), 2 deferred, **137 issue drafts**.

---

## 4. Amendments to open issues

None: the project has no open issues and an empty queue.

---

## 5. Reconciling SRC-14's SpecItOut assumptions with this prototype

SRC-14#p1 and #p8 assume one SpecItOut spec per iteration in `docs/specs/`, plus ADRs, schema,
file-format and test-plan folders. In this prototype the VibeItOut tiers on the `docs` branch replace
them, as follows:

| SRC-14 assumes | In this prototype |
|---|---|
| `docs/specs/Inn-*.md` per iteration | The stage's milestone. Just before a stage is filed, vibe-plan defines its features (definition), designs the screens and use cases it touches (design), and specifies `R-AREA-nnn` with `TC-n` (specification). Each stage is done just in time, so the documents never run far ahead of code. SRC-2 IDs (SK-1, UF-23) are carried as citations (`SRC-2#p15 SK-6`) in the feature clauses and the R-items, not as item IDs. |
| `docs/design/` (design doc, UX doc, reference guide) | Already ingested as SRC-2, SRC-3 and SRC-5. They stay verbatim. |
| `docs/tutorials/` | SRC-6 to SRC-12. A tutorial step becomes a feature AC and a `TC-n` named after the step. |
| `docs/adr/` | Product choices become definition decisions `DEC-n`: Qt shell (Q3), MIT licence, dependencies. Technical decisions become specification `A-` items: the C ABI, stateless evaluation, persistent naming, command log, and evaluator cache. |
| `docs/interface/`, `docs/file-format/` | The schema files live in code on `main` (code is the truth). `A-` items describe them as built. |
| `docs/test-plan/` step index | Replaced by `TC-n` `verifies:` links and `vio-docs coverage`. Tester setup (`feedback.md`) becomes an implementation narrative page. |
| DoD 5: "tutorial text and reference guide corrected where the build differs" | Sources are never edited. As-built corrections go to features, design items and R-items. A revised tutorial would be a new source. |
| DoD 4: Qt Test scripts diffed against tutorial images | Acceptance scripts are `TC-n` Qt Test cases that assert state through the C interface and widget object names. Screenshots of the running build become the design items' `mockup.png`. A pixel diff against tutorial images needs their renderers, and those images are mockups rather than app captures, so diffing is Q2. |
| DoD 2–3: 85% coverage, Doxygen comments checked in CI | These are not VibeItOut floors (tests and `vio-docs check` are). The plan adds them as CI reports in S0-2; whether they become gates is the developer's call. |
| DoD 6: moderated session at each phase gate | This is outside the queue. It is recorded as the stage's gate and done by the developer at HackPGH. |

---

## 6. Reuse

| What | Where (per the sources) | Brought in |
|---|---|---|
| qt-app template: `src/core/title.*`, `src/main.cpp`, `tests/core_tests.cpp` | this repo | S0-1 (reshaped into core/shell; core tests move to GoogleTest) |
| Open CASCADE 8, PlaneGCS, Eigen, Clipper2, lib3mf, Dawn, GoogleTest (vcpkg, pinned) | SRC-4#p3–p4 (in sdd.json, `evaluated: false`) | OCCT/Eigen/GTest S0-1; Dawn S0-6; PlaneGCS S1-1; lib3mf S5-5; Clipper2 S10-3. Each is evaluated per CLAUDE.md when it is first added. |
| OpenCAMLib (LGPL-2.1+) | SRC-2#p42 (not in sdd.json) | S11-2, after evaluation |
| Freerouting via Specctra DSN (double-sided boards) | SRC-2#p44 | Not scheduled in any iteration; noted only |
| Tutorial renderers `tut/*.py` (step lists, tutorial images) | SRC-14#p8 (not in this repo) | S0-9, if supplied (Q2) |
| Reference-guide renderer (tool pictures) | SRC-2#p33 UF-110 (not in this repo) | S3-12, if supplied (Q2) |
| Tutorial screenshots as UI specs | SRC-2#p61, SRC-6–12 | Design-item mockups per stage |
| Electron prototype | SRC-4#p1 says it is throwaway | Not reused |

---

## 7. Questions for the developer (most blocking first)

1. **Missing acceptance sources.** SRC-14 uses the S2 camera-slider tutorial (S2, S13, S14a), a
   proto-board tutorial and a "Rover" gate (S14b), but none of them is in the batch. Options: (a) ingest
   them as a new batch; (b) accept those stages on the S1/S3–S8 steps that exist and on the drafts' own
   ACs; (c) write the missing scenario steps as features' ACs now.
2. **Acceptance screenshots and renderers.** Should acceptance compare against the tutorial images,
   which needs `tut/*.py` in this repo, or only app-to-app (visual regression from the first accepted
   capture)? And should the `tut/*.py` and reference-guide renderers be brought into the repo (for S0-9
   and S3-12)?
3. **Shell spike.** The template is already Qt. Options: (a) record Qt as decided (DEC-1) and skip the
   spike; (b) run the one-week Qt vs Positron spike in S0 (SRC-4#p11) before S0-6.
4. **iPadOS/WASM smoke builds.** sdd.json lists desktop targets only. Keep S0-11 in S0 as SRC-14 says,
   or defer it to S17/S18?
5. **Unallocated requirements.** Options for SK-5 (equation curves, text), FT-6 (Bend) and CM-9–11:
   SK-5 text in S8-8 (planned) and involute in S13-2; FT-6 in S15 or post-1.0; CM-9/10 in S11 or
   post-1.0; CM-11 post-1.0 (Could).
6. **PCB milling before boards.** EL-3 (S11) comes before in-app boards (S14a). Options: (a) S11-3 mills
   imported copper layers (SVG/DXF) and connects to boards in S14a (planned); (b) move EL-3 to S14a and
   make S11 relief only.
7. **Early releases.** Do releases 0.1, 0.2 and 0.3 go to members as unsigned CI builds (S5-10), or
   wait for S16 installers? And where do Help › Report a problem issues go: `hackpgh/HackCAD`
   (SRC-14#p8) or this prototype's `hackpgh/HackCAD-prototype`?
8. **Profiles to ship (S5, S6).** Which Prusa and Bambu Lab models, and which Genmitsu model with what
   travel? (SRC-2#p61, open.)
9. **Prototype scope.** SRC-14 runs to a signed 1.0, but a VibeItOut prototype graduates into SpecItOut
   repositories rather than shipping. Should the prototype stop at a stage (for example after S5 /
   release 0.1) and graduate, or run to S16?

---

result: plan written. 18 active stages (S0–S16 with S14a/S14b) plus 2 deferred (S17, S18); 137 issue drafts; 9 questions.
