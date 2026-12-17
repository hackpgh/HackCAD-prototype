---
id: R-SKT-035
title: The Corners panel and the corner badges
status: active
version: 0.10.36
rev: 1
page: REQ.SKT
slot: reqs
order: 35
source: [F-SKT-7.C3, F-SKT-7.AC6]
constrained_by: [A-UI-1]
requires: [R-SKT-034, R-SKT-033]
design: [SCR-SKETCH-03]
hash: f7d86f9d9619
pins: [specification@0.10.28]
refs: [A-UI-1, R-SKT-033]
---

C1: A-UI-1 MUST show the Corners panel when a closed sketch shape with at least three corners is selected, and "Close this outline to set its corners" for an open outline.
C2: A-UI-1 MUST draw in the panel a map of the shape with one button per corner, showing its group's letter and colour, and the same letters as badges beside the corners in the viewport while the shape is selected and no tool is active.
C3: A-UI-1 MUST give a corner its own group on Alt-click, or on a click followed by Own value.
C4: A-UI-1 MUST put corners selected with Shift-click into the first one's group on Make equal.
C5: A-UI-1 MUST move a corner to another group when its button or badge is dropped on that group's letter.
C6: A-UI-1 MUST accept the same actions on the map and on the badges.
C7: A-UI-1 MUST colour group A blue and group B green, further groups orange, purple, brown and dark red in turn, and show the letter wherever the colour appears.
C8: A-UI-1 MUST put the group's dimension on one corner only and show the others as equal, as R-SKT-033 describes.
C9: A-UI-1 MUST name each corner button for a screen reader with its place, group and value, and let the arrow keys move between corners.
V1: The steps of SRC-18's worked example are played on the map and again on the badges, with the same result.
