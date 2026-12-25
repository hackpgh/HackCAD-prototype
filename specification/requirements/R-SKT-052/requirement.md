---
id: R-SKT-052
title: A polygon keeps its number of sides and width
status: active
version: pending
rev: 2
page: REQ.SKT
slot: reqs
order: 52
source: [F-SKT-2.C6, F-SKT-2.AC8, SRC-41]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-009, R-SKT-017, R-APP-029]
design: [SCR-SKETCH-02.E8, SCR-SKETCH-02.S5, SCR-SKETCH-02.S6, SCR-SKETCH-02.I4, SCR-SKETCH-01.I20]
hash: c9e683e0697e
refs: [A-DOC-1, A-UI-1, R-SKT-058]
pins: [specification@0.20.9]
---

C1: A-DOC-1 MUST keep with each polygon drawn by the Polygon tool its number of sides, its centre point, its construction circle and its lines, so that they are found again as one polygon after the project is saved and opened.
C2: A-UI-1 MUST show a "Polygon" section with the fields "Sides", "Width" and "Angle" (R-SKT-058) in the right panel, below the Name field and above the Constraints list, while one polygon is selected (one or more of its sides, or its construction circle) in an open sketch and no tool is on.
C3: A-UI-1 MUST show in "Width" the polygon's corner-to-corner width, and accept there a number, a parameter or a formula as other size fields do.
C4: A-DOC-1 MUST redraw a polygon with a new number of sides from 3 to 64 around the same centre, with the same construction circle and width and its first corner at the same angle, with equal sides and every corner on the circle, as one undo step.
C5: A-DOC-1 MUST keep the rules on the centre, the construction circle and the sides that remain when the number of sides changes, and remove the rules on sides that no longer exist.
C6: A-UI-1 MUST say under the fields how many rules went with removed sides, such as "2 rules on the removed sides were removed", until the selection changes.
C7: A-UI-1 MUST refuse a number of sides that is not whole or is outside 3 to 64 with "A polygon has 3 to 64 sides" under the field, and change nothing.
C8: A-UI-1 MUST change the number of sides by one with the − and + buttons of the Sides field and with Up and Down while the field has the focus.
C9: A-DOC-1 MUST treat a polygon drawn before C1, which has no kept number of sides, as a polygon when its lines form a closed chain of equal lines with every corner on one construction circle, and otherwise show no Polygon section for it.
V1: A polygon whose number of sides changes in the panel loses its centre, its width or its regularity, or the change takes more than one undo.
