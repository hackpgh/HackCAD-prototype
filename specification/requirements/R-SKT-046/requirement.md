---
id: R-SKT-046
title: Marks and size labels give way where the sketch is too small to read
status: active
version: 0.12.7
rev: 2
page: REQ.SKT
slot: reqs
order: 46
source: [F-SKT-3.C7, F-SKT-3.AC7]
constrained_by: [A-DOC-1, A-REND-1, A-UI-1]
requires: [R-SKT-018, R-SKT-032]
design: [SCR-SKETCH-01.E5, SCR-SKETCH-01.E14, SCR-SKETCH-01.S9]
hash: ce7a4e63f2ba
refs: [A-DOC-1, A-REND-1, A-UI-1, R-SKT-018]
pins: [specification@0.20.9]
---

C1: A-REND-1 MUST leave out the glyph of a rule while the shortest curve the rule ties is shorter than 36 px on screen at 100 % interface scale, growing with the scale, where a point counts as the shortest curve that ends at it, a closed curve (a circle, an ellipse, a closed outline) by its widest extent on screen, and the mark of a shape taken over from elsewhere by that shape; a rule that ties no curve is not left out by C1.
C2: A-REND-1 MUST leave out a dimension, its label, lines and arrows, while the length it measures is shorter than 24 px on screen, a radius or a diameter counting by its diameter and an angle by the shorter of its two lines.
C3: A-REND-1 MUST bring back a glyph left out by C1 only at 40 px or more, and a dimension left out by C2 only at 28 px or more.
C4: A-REND-1 MUST NOT draw a glyph over another glyph or over a dimension label, and MUST leave out a glyph that finds no free place within two glyph boxes of its geometry.
C5: A-REND-1 MUST draw the marks of rules in conflict, and those of the selected and the hovered shapes, whatever C1, C2 and C4 leave out.
C6: A-UI-1 MUST show in the hint bar, left of the mark filter, "1 mark hidden at this zoom" or "N marks hidden at this zoom" while C1, C2 or C4 leave marks out, with the tooltip "Zoom in to see them, or select a shape to see its marks", and nothing while none is left out.
C7: A-DOC-1 MUST NOT change a rule, a hidden glyph or the member's filter when a mark is left out or comes back.
C8: A-REND-1 MUST apply C1 to C6 only to the marks that the filter of R-SKT-018 shows.
C9: A-UI-1 MUST show the count of C6 as "N hidden" when the hint bar has no room for its words beside its other parts at their smallest, and only after that MUST give the three buttons of the mark filter the words All, Dimensions and None, a button's tooltip then starting with its full words and its accessible name staying its full words.
V1: A sketch of 40 rules is zoomed out from where every mark is drawn until it is about 150 px across and in again; at each step the drawn marks are counted and checked for overlaps, and the rules are compared with those before.
