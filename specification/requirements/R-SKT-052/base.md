---
id: R-SKT-052
title: A polygon keeps its number of sides and width
status: active
version: 0.18.0
rev: 0
page: REQ.SKT
slot: reqs
order: 52
source: [F-SKT-2.C6, F-SKT-2.AC8, SRC-41]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-009, R-SKT-017, R-APP-029]
design: [SCR-SKETCH-02.E8, SCR-SKETCH-02.S5, SCR-SKETCH-02.S6, SCR-SKETCH-02.I4, SCR-SKETCH-01.I20]
hash: 111645d1cde1
---

C1: A-DOC-1 MUST keep with each polygon drawn by the Polygon tool its number of sides, its centre point, its construction circle and its lines, so that they are found again as one polygon after the project is saved and opened.
C2: A-UI-1 MUST show a "Polygon" section with the fields "Sides" and "Width" in the right panel, below the Name field and above the Constraints list, while one polygon is selected (one or more of its sides, or its construction circle) in an open sketch and no tool is on.
C3: A-UI-1 MUST show in "Width" the polygon's corner-to-corner width, and accept there a number, a parameter or a formula as other size fields do.
C4: A-DOC-1 MUST redraw a polygon with a new number of sides from 3 to 64 around the same centre, with the same construction circle and width and its first corner at the same angle, with equal sides and every corner on the circle, as one undo step.
C5: A-DOC-1 MUST keep the rules on the centre, the construction circle and the sides that remain when the number of sides changes, and remove the rules on sides that no longer exist.
C6: A-UI-1 MUST say under the fields how many rules went with removed sides, such as "2 rules on the removed sides were removed", until the selection changes.
C7: A-UI-1 MUST refuse a number of sides that is not whole or is outside 3 to 64 with "A polygon has 3 to 64 sides" under the field, and change nothing.
C8: A-UI-1 MUST change the number of sides by one with the − and + buttons of the Sides field and with Up and Down while the field has the focus.
C9: A-DOC-1 MUST treat a polygon drawn before C1, which has no kept number of sides, as a polygon when its lines form a closed chain of equal lines with every corner on one construction circle, and otherwise show no Polygon section for it.
V1: A polygon whose number of sides changes in the panel loses its centre, its width or its regularity, or the change takes more than one undo.
<!-- file: TC-1.md -->
---
id: TC-1
title: A hexagon becomes an octagon
verifies: [C1, C2, C3, C4, C8]
---

Qt Test, shell and core.

**Given** a sketch with a hexagon of width 40 mm centred at (10, 5), first corner at 0°, drawn with the Polygon tool; the project saved and opened again.

**When** one side of the hexagon is selected with no tool on; 8 is typed into Sides and Enter pressed; then + is clicked; then Down is pressed in the field; then undo is pressed three times.

**Then** the right panel shows "Name", then "Polygon" with Sides 6 and Width 40, then "Constraints"; after Enter the polygon has 8 equal sides, its centre at (10, 5) within 1e-6 mm, every corner on a 40 mm circle and the first at 0°; + makes 9 sides and Down 8; each change is one undo step, and three undos give the hexagon back.
<!-- file: TC-2.md -->
---
id: TC-2
title: Rules on removed sides, and counts refused
verifies: [C5, C6, C7]
---

Qt Test, shell and core.

**Given** an octagon whose centre is fixed to the origin, with a horizontal rule on its first side and on its seventh side.

**When** its Sides is set to 6; then to 2, to 65 and to 5.5.

**Then** the centre rule and the rule on the first side stay, the rule on the seventh side is gone, and "1 rule on the removed sides was removed" stands under the fields; 2, 65 and 5.5 each show "A polygon has 3 to 64 sides" and leave the hexagon unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: A polygon from before
verifies: [C9]
---

Qt Test, core.

**Given** a project saved before polygons kept their count, with a pentagon drawn by the Polygon tool and a closed chain of five lines that are not equal.

**When** each is selected in the open sketch.

**Then** the pentagon shows the Polygon section with Sides 5 and its width; the uneven chain shows none.
<!-- file: prose.md -->
**Requirement.** A polygon remembers that it is one. Selecting it in an open sketch shows its number of sides and width in the panel, and changing the count redraws it in place as one undo step; rules on sides that are gone go with them, and the panel says how many.

**Rationale.** Testers found the number of sides hard to set while drawing and could not change it afterwards without drawing again (SRC-41). Until now the core made a polygon from a construction circle, lines and rules, and kept no count (Draft::polygon), so C1 adds a record of it. C9 lets polygons in existing projects be found from their shape.

**Verification.** Qt Test on an open sketch, reading the entities and rules of the core.
