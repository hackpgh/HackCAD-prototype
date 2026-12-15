---
id: R-SKT-011
title: Closed outlines become regions
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 11
source: [F-SKT-2.C4, F-SKT-2.AC3, F-SKT-2.AC6]
constrained_by: [A-KERN-1, A-UI-1]
requires: [R-SKT-008]
design: [SCR-SKETCH-01.E10, SCR-SKETCH-01.S5]
hash: 2c15485b3da3
pins: [specification@0.5.0]
---

C1: A-KERN-1 MUST find every smallest closed region bounded by the sketch's non-construction curves, whose ends meet within 1e-6 mm.
C2: A-KERN-1 MUST treat a closed outline inside a region as a hole of that region and as a region of its own.
C3: A-KERN-1 MUST name each region from the IDs of the entities that bound it, so that the name is the same after a rebuild that keeps those entities.
C4: A-UI-1 MUST shade each region lightly, and update the shading in the same frame in which the outline closes or opens.
C5: A-KERN-1 MUST report no region for an outline that crosses itself, together with the crossing point and the two entities.
C6: A-UI-1 MUST circle the crossing and show "This outline crosses itself here" in the hint bar.
V1: The region count, areas and names of each fixture sketch match the expected values.
<!-- file: TC-1.md -->
---
id: TC-1
title: Plate with a hole
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a 100 × 60 rectangle with a Ø20 circle inside it.

**When** the regions are computed.

**Then** there are two, with areas 6000 − 100π = 5685.84 mm² (one hole) and 314.16 mm², each within 0.01.
<!-- file: TC-2.md -->
---
id: TC-2
title: Names are stable
verifies: [C3]
---

Framework: GoogleTest.

**Given** the same sketch with its region names noted.

**When** the rectangle's width changes to 140 and the circle moves by 10 mm.

**Then** both names are the same.
<!-- file: TC-3.md -->
---
id: TC-3
title: Shading follows the outline
verifies: [C1, C4]
---

Framework: Qt Test.

**Given** three sides of a square drawn with the Line tool.

**When** the fourth side is drawn to the first point; then it is turned into construction.

**Then** the region's shaded item appears when the side is finished, and is gone after the second step.
<!-- file: TC-4.md -->
---
id: TC-4
title: A bow tie
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** the Line tool.

**When** a closed outline is drawn through (0,0), (40,30), (40,0), (0,30) and back.

**Then** no region is shaded, the reported crossing is (20,15), and the hint bar reads "This outline crosses itself here".
<!-- file: prose.md -->
**Requirement.** Whenever lines and curves close up, the enclosed area shades to show that it can be pushed or pulled into a solid. The ends must meet exactly (within 1e-6 mm, an assumed tolerance), which joined ends always do. The smallest closed areas count: a line across a rectangle gives two. A shape inside another is a hole in the outer one and a region of its own. Construction lines never bound a region.

A region's name comes from the items around it, so a solid made from it still finds it after sizes change. An outline that crosses itself gives no region. The crossing is circled, and the hint bar says "This outline crosses itself here".

**Rationale.** Shading is the member's only sign that a shape is closed. Saying where an outline crosses itself replaces the usual guesswork about why the extrude will not work.

**Verification.** The region count, areas and names of each fixture sketch match the expected values.

- TC-1 (GoogleTest): Plate with a hole.
- TC-2 (GoogleTest): Names are stable.
- TC-3 (Qt Test): Shading follows the outline.
- TC-4 (Qt Test): A bow tie.
