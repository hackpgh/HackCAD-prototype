---
id: R-TYPE-017
title: Common tools in every project type
status: active
version: 0.13.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 17
source: [F-TYPE-1.C6, F-TYPE-1.AC6, F-TYPE-1.C4, SRC-38]
constrained_by: [A-PROF-1, A-UI-1]
requires: [R-TYPE-001, R-TYPE-006, R-TYPE-007]
design: [SCR-SHELL-05.E2, SCR-SHELL-05.S4, SCR-SHELL-05.I8, SCR-MODEL-01.E3]
hash: db4fb12a4aab
---

C1: A-PROF-1 MUST ship one list of common tools, shared by every project type, as data: `sketch`, `extrude`, `revolve`, `sweep`, `loft`, `edges`, `hole`, `pattern`, `combine` and `measure`, in this order.
C2: A-PROF-1 MUST list in each built-in type profile only its own tools: woodworking `cut_from_stock`, `joinery`, `arrange`, `exploded_view`; print3d `split`, `shell`, `fits`, `colour`, `orient`, `text`; electronics `board`, `place_part`, `route`, `enclosure`, `design_check`; machining `hole_wizard`, `thread`, `pocket`, `chamfer`, `tolerance`.
C3: A-UI-1 MUST offer, in the Model set of the toolbar of every project type while "Show all tools" is off, the common tools first, then the type's own tools, each tool once, of each only those that can use the selection (R-TYPE-006 C3).
C4: A-UI-1 MUST move the type's own tools into "More ▾", last first, before any common tool, when the toolbar has no room for all of them.
C5: A-UI-1 MUST begin the All crafts group shown while "Show all tools" is on with the common tools, in the order of C1.
C6: A-PROF-1 MUST drop from the tools of a space profile those that are common, so that each is offered once, in the place of C3.
V1: A new project of each type, with nothing selected, shows the common tools first and then its own; a narrow window moves its own tools into More first.
<!-- file: TC-1.md -->
---
id: TC-1
title: The common list and the profiles
verifies: [C1, C2, C6]
---

Framework: GoogleTest.

**Given** the shipped data files, and a space profile for woodworking that lists `sketch` and `joinery`.

**When** the profiles are read.

**Then** the common list is exactly `sketch`, `extrude`, `revolve`, `sweep`, `loft`, `edges`, `hole`, `pattern`, `combine`, `measure`; no built-in profile lists any of them, and each lists exactly the tools of C2; the space profile's tools are `sketch` once, among the common tools, and then `joinery`.
<!-- file: TC-2.md -->
---
id: TC-2
title: Common tools first in every type
verifies: [C3, C5]
---

Framework: Qt Test.

**Given** a window 1600 px wide, and a new project of each of the four types with nothing selected and "Show all tools" off.

**When** the Model toolbar is read; then a flat face of a box is selected; then "Show all tools" is turned on.

**Then** each toolbar begins Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Combine, Measure, followed by that type's own tools, none twice, none in "More ▾"; with the face selected only the tools that can use a face show, the common ones first; with all tools shown the All crafts group begins with the ten common tools in that order.
<!-- file: TC-3.md -->
---
id: TC-3
title: A narrow window keeps the common tools
verifies: [C4]
---

Framework: Qt Test.

**Given** a new Woodworking project with nothing selected, tool pictures shown.

**When** the window is narrowed until the toolbar cannot hold every tool, and then further, step by step.

**Then** Exploded view, then Arrange, then Joinery, then Cut from stock move into "More ▾" before any common tool does; only when all four are there does Measure follow, then Combine.
<!-- file: prose.md -->
**Requirement.** Ten modelling tools are common to every project type: Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Combine and Measure. They are one shared list in the data, and the Model toolbar of every type shows them first, then the type's own tools. Where the toolbar is too narrow, the type's own tools go into "More ▾" before any of them.

**Rationale.** The developer found Extrude, Sketch, Fillet and Pattern ("repeat") only behind Show all tools in a Woodworking project (SRC-38). Each profile listed its own idea of the basic tools: Revolve, Sweep and Loft were in no woodworking list, and the woodworking tools came first, so in a narrow window the basic tools were the ones moved into More. One shared list puts them in every type in the same place.

**Notes for the builder.** The list lives in the data beside the profiles (for example a `common` key of `tool_sets.json`, or its own file); the profiles drop those IDs. `ToolRegister::tools()` puts the common list before the type's own tools; `groups()` puts it first in All crafts. Tools no issue has built yet (Fillet and chamfer #40, Hole #42, Pattern #43, Combine, Measure #144) stay on the toolbar, greyed, saying they come in a later version (R-TYPE-006). Shell and Text stay with 3D print; Chamfer stays with Machining beside the common Fillet and chamfer.

**Verification.** A new project of each type, with nothing selected, shows the common tools first and then its own; a narrow window moves its own tools into More first.

- TC-1 (GoogleTest): The common list and the profiles.
- TC-2 (Qt Test): Common tools first in every type.
- TC-3 (Qt Test): A narrow window keeps the common tools.
