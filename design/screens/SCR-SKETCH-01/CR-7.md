---
id: SCR-SKETCH-01.CR-7
target: SCR-SKETCH-01
kind: correction
version: 0.8.3
date: 2026-12-16
issue: "#18"
summary: "as built (#18): the arrows (one for each direction, at most 12, none for a size), the words in the hint bar, Lock position on a shape or an empty place, the rebuild time after the message of the status bar, and what the solver says of whole shapes"
pins: [definition@0.4.3]
from: 61908177bfb8
to: 9c7c83311b9f
---

## Clauses

@ E7 replace
- Free-motion arrows | the remaining directions of the selected item | appear on selecting blue geometry; they are not handles
+ Free-motion arrows | the remaining directions of the selected item, one arrow with two heads for each and a curved one for a turn, and none for a size | appear on selecting blue geometry, at most 12 at once with the last selected first; they are not handles and stand clear of marks and size labels
@ E8 edit
~ Status bar text | "2 things free: height, position", "Fully defined" or "Two rules disagree" | {+underlined while something is free; +}click{+ selects and+} highlights the free items
@ E11 edit
~ Hint bar | one sentence for the active [-tool-]{+tool, or how the one selected shape can still move and what of it is not set yet+} | for example "Click the centre, then drag the long axis"
@ I6 edit
~ right-click {+a shape, or an empty place for +}the{+ whole+} sketch ▸ Lock position: pins it to the origin, or to a selected projected [-point-]{+point; grey with "Already in place" when nothing there can move+}

## Files

(none)
