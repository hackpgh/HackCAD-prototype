---
id: R-TYPE-001
title: The four built-in project types
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 1
source: [F-TYPE-1.AC1, F-TYPE-1.AC2, F-TYPE-1.C2, F-TYPE-2.C1, SRC-15#p5, SRC-15#p6, SRC-18#p30]
constrained_by: [A-PROF-1]
design: [SCR-SHELL-01.E1, SCR-SHELL-01.E3]
requires: [R-APP-009]
hash: e710c219f4a5
---

C1: A-PROF-1 MUST ship four type profiles with the IDs `woodworking`, `print3d`, `electronics` and `machining`, each as one data file.
C2: A-PROF-1 MUST give each profile a name, start templates, default units, ordered toolbar groups, ordered library shelves, included tool sets, a drawing template and default export formats.
C3: A-PROF-1 MUST set the default units to inch fractions for woodworking, millimetres for 3D print and electronics, and decimal inches for machining.
C4: A-PROF-1 MUST order the shelves as follows: woodworking Lumber, Sheet goods, Hardware; 3D print Printer profiles, Hardware; electronics Boards, Controls, Power, Motion; machining Metal stock, Profiles, Motion, Hardware.
C5: A-PROF-1 MUST set the default exports as follows: woodworking PDF, CSV, DXF; 3D print STL, 3MF; electronics G-code, STL; machining PDF, DXF, STEP.
C6: A-PROF-1 MUST describe five tool sets as data (Motion, Electronics, CNC toolpaths, 3D print, Casting), each with its toolbar group and shelves, and mark Electronics as included in `electronics` and 3D print in `print3d`.
C7: A-PROF-1 MUST ignore a toolbar or shelf ID that this version does not provide, and log it once.
V1: A new project of each type shows the units and shelves listed here.
<!-- file: TC-1.md -->
---
id: TC-1
title: Contents of the shipped profiles
verifies: [C1, C2, C3, C4, C5]
---

GoogleTest, core.

**Given** the profile files in the app's resources.
**When** they are loaded.
**Then** there are exactly four with the IDs listed; none has an empty name, toolbar, shelf list, drawing template or export list; and units, shelves and exports equal the table in order.
<!-- file: TC-2.md -->
---
id: TC-2
title: Tool sets and unknown IDs
verifies: [C6, C7]
---

GoogleTest, core.

**Given** the shipped tool sets, and a copy of `print3d` with the toolbar ID `future.tool` listed twice.
**When** the sets that can be added are requested for each type, and the copy is loaded.
**Then** electronics offers four sets without Electronics; 3D print offers four without 3D print; woodworking and machining offer all five; and the copy loads without `future.tool`, with one log line.
<!-- file: prose.md -->
**Requirement.** Four project types ship as data files: Woodworking, 3D print, Electronics and Machining. Each gives start templates, default units, the order of toolbar groups and library shelves, the tool sets it includes, a drawing template and default exports.

| | Woodworking | 3D print | Electronics | Machining |
|---|---|---|---|---|
| Units | inch fractions | mm | mm | decimal inches |
| Shelves | Lumber, Sheet goods, Hardware | Printer profiles, Hardware | Boards, Controls, Power, Motion | Metal stock, Profiles, Motion, Hardware |
| Exports | PDF, CSV, DXF | STL, 3MF | G-code, STL | PDF, DXF, STEP |
| Tools first | cut from stock, joinery, arrange, exploded view | split with pins, shell, fits, colour, orient | board, place part, route, enclosure | hole wizard, thread, pocket, chamfer, tolerance |

Five tool sets can be added to any type: Motion, Electronics, CNC toolpaths, 3D print and Casting. Electronics is already part of the electronics type, and 3D print of the 3D print type. IDs of tools or shelves that do not exist yet are ignored and logged once, so a profile can be complete before every tool is built.

Decimal inches for machining is assumed, because the design allows inches or millimetres and the cast-frame tutorial switches to millimetres. The shelf lists combine the design document's table with what the tutorials show.

**Rationale.** Types as data keep one core for four crafts (SRC-15#p45).

**Verification.** GoogleTest reads the shipped files.
