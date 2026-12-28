---
id: R-FEAT-027
title: Put a drawing on a face at an exact size
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 27
requires: [R-FEAT-009]
source: [F-FEAT-11.AC3, F-FEAT-11.AC5, F-FEAT-11.C1]
constrained_by: [A-XCH-1, A-EVAL-1, A-UI-1, A-FILE-1]
design: [SCR-MODEL-14.E1, SCR-MODEL-14.E3, SCR-MODEL-14.E5, SCR-MODEL-14.E9, SCR-MODEL-14.S1, SCR-MODEL-14.S2, SCR-MODEL-14.S4]
hash: 3d7a0c339592
pins: [specification@0.21.3]
---

C1: A-XCH-1 MUST read lines, arcs, circles, ellipses, splines and Bézier paths from SVG and DXF files as exact curves, and filled SVG shapes as closed outlines.
C2: A-XCH-1 MUST take the size from the file's units, and 96 units per inch for an SVG without units.
C3: A-EVAL-1 MUST scale the drawing evenly to the typed width and centre its bounding box on the face until the member moves or turns it.
C4: A-XCH-1 MUST report the number of closed and open outlines and the two ends of each open one.
C5: A-EVAL-1 MUST close gaps of up to 0.01 mm on request, and leave open outlines out of raised or sunk shapes.
C6: A-FILE-1 MUST store the drawing in the project, so that the original file is not needed again.
C7: A-XCH-1 MUST refuse a file without outlines and one over 50 MB or 100,000 curves, with the reason, and MUST ignore scripts and links in SVG files.
V1: A drawing with known sizes is placed and measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Compass rose
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** an SVG of 400 × 400 units without units, and a 12 × 18 in panel.

**When** it is dropped, and the width is set to 6 in.

**Then** at first it is 4.167 in wide; then 6.000 in in both directions (± 0.001), and its centre is the panel's centre; a circle in the file is still a circle.
<!-- file: TC-2.md -->
---
id: TC-2
title: Open outlines
verifies: [C4, C5]
---

GoogleTest.

**Given** a DXF with 14 closed outlines, one with a 0.005 mm gap and one with a 2 mm gap.

**When** it is dropped, engraved, and "Close gaps" is clicked.

**Then** the report says 14 closed and 2 open with their end points; 14 are engraved, then 15.
<!-- file: TC-3.md -->
---
id: TC-3
title: Stored and safe
verifies: [C6, C7]
---

GoogleTest.

**Given** an SVG with a script and an external image link, an empty SVG, and a 60 MB file.

**When** each is dropped; the first file is then deleted and the project reopened.

**Then** the first is placed without any network or script activity and is still there after reopening; the others are refused as "no outlines" and "too large".
<!-- file: prose.md -->
**Requirement.** An SVG or DXF file dropped on a face is placed in its middle at the size stored in the file; typing a width scales it evenly. It can then be dragged and turned. Curves stay exact. The report after the drop says how many outlines are closed and how many open, and Show leads to the ends of an open one. Gaps of up to 0.01 mm can be closed with one click. Open outlines are not raised or sunk. The drawing is stored in the project. A file without outlines, or one that is too large (over 50 MB or 100,000 curves; assumed), is refused with the reason. Scripts and links inside an SVG are ignored. An SVG without units is read at 96 units per inch, as the format defines.

**Rationale.** Members bring artwork from Illustrator and Inkscape, and it usually arrives at the wrong size (SRC-26#p15). Shared files must not be able to run anything (SRC-15#p58).

**Verification.** Known drawings with checked sizes.
