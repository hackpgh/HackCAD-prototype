---
id: F-VIEW-7
title: Measure
status: active
version: 0.3.0
rev: 0
page: FEAT.VIEW
slot: features
order: 7
source: [SRC-32, SRC-18#p28]
requires: [F-VIEW-1]
hash: dce49fed345f
pins: [definition@0.4.3]
---

G1: A member can check a size in the model at any time, without drawing or changing anything.
C1: A distance, an angle or a radius can be read from anything the member clicks: points, edges, faces, and the lines and circles of a visible sketch. Must.
C2: The measurement is between two picks, or of a single pick: the length of an edge, the radius and diameter of a round one. Must.
C3: It works within one part and between different parts and reference bodies. Must.
C4: A measurement is a reference value only; the model, its history and its exports do not change. Must.
C5: The value can be copied. Should.
AC1: Two opposite corners of a 40 x 20 x 10 mm box measure 45.83 mm apart, with 40, 20 and 10 mm shown along X, Y and Z (UC-1).
AC2: A single click on the edge of an 8 mm hole shows a diameter of 8 mm and a radius of 4 mm (UC-1).
AC3: Two holes show the distance between their centres as well as the gap between their edges (UC-1).
AC4: The gap between two parts of an assembly can be measured where they stand (UC-2).
AC5: After any number of measurements the project has no new history step and no unsaved change (UC-1).
N1: The reference guide lists this tool (SRC-18#p28), but no iteration of the V1 plan built it. The developer added it as necessary (SRC-32).
<!-- file: prose.md -->
**Problem.** Members constantly need to know how far apart two things are: will this screw reach, is this wall thick enough, does the drawer clear the rail. Without a measuring tool they must add a dimension to a sketch just to read a number, which changes the model.

**Change.** Measure reads a distance, an angle or a radius from whatever the member clicks, in one part or between parts. One click on an edge gives its length, or the diameter and radius if it is round. A second click gives the distance or the angle between the two. For round things, the distance between centres is shown as well as the gap, because either may be the one wanted.

The value is for reading only. Nothing joins the history, nothing needs saving, and exports are unaffected.

**Done when.** The corners of a 40 x 20 x 10 mm box measure 45.83 mm apart, an 8 mm hole shows 8 mm diameter and 4 mm radius, two holes show the distance between their centres, the gap between two parts can be read, and the project is unchanged afterwards.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Check a size
---

**Actor:** Member designing a part. **Precondition:** The project has at least one body or visible sketch.

**Goal:** Know a distance, an angle or a hole size.

**Outcome:** The member has read the value, and the project is unchanged.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Check the clearance between parts
---

**Actor:** Member fitting parts together. **Precondition:** Two parts, or a part and a reference body, are visible.

**Goal:** Know whether there is room between them.

**Outcome:** The member knows the smallest gap and where it is.
