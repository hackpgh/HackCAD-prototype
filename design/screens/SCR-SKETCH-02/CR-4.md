---
id: SCR-SKETCH-02.CR-4
target: SCR-SKETCH-02
kind: revision
version: 0.14.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): rename in place by double-click in the model tree and Sketches tab, Name field in Properties, Enter or Edit sketch opens (UC-MODEL-13, SCR-MODEL-01, SCR-SKETCH-06, SCR-SKETCH-02, SCR-SKETCH-01); polygon section and plain typed fields (SCR-SKETCH-02 E8, SCR-SKETCH-01 E4 E16 I20); drag orbits, Option+drag pans, Shift+drag boxes, sideways scroll pans (SCR-SHELL-06, DLG-SHELL-03, UC-SHELL-04)"
pins: [definition@0.9.0]
from: 31717c134587
to: b9ff348602ee
---

## Clauses

@ meta.serves
- [F-SKT-3]
+ [F-SKT-3, F-APP-6 (E7 I3), F-SKT-2 (E8 S5 S6 I4)]
@ meta.satisfies
- [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8]
+ [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC8]
@ meta.source
- [SRC-38, SRC-15#p40, SRC-18#p7]
+ [SRC-41, SRC-38, SRC-15#p40, SRC-18#p7]
@ E7 insert after E6
+ Name field | the open sketch's name | at the top of the right panel, above E1 and any shape section (E8), labelled "Name"; renames the sketch as SCR-MODEL-01.I6 does (I3)
@ E8 insert after E7
+ Polygon section | the selected polygon's number of sides and width | between E7 and E1, only while one polygon is selected (a side, or all of its sides) and no tool is on: heading "Polygon", then "Sides" (3 to 64, with − and + buttons) and "Width" (corner to corner, a number, a parameter or a formula as SCR-PARAM-02 takes it) (I4)
@ S5 insert after S4
+ state sides refused: a number of sides outside 3 to 64, or not whole → "A polygon has 3 to 64 sides" under the field; the polygon does not change
@ S6 insert after S5
+ state rules dropped: a smaller number of sides took away sides that had rules → a line under the fields says "2 rules on the removed sides were removed" until the next selection
@ I3 insert after I2
+ in E7, Enter or leaving the field keeps a valid name as one undo step, Esc puts the old name back; an empty or taken name shows its reason under the field (SCR-MODEL-01.S6)
@ I4 insert after I3
+ in E8, Enter, leaving the field or a − or + click redraws the polygon at once with the new number of sides or width, around the same centre and with its first corner at the same angle, as one undo step; rules on the sides that remain stay (S6)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The list in the right panel that says, in sentences, which rules hold the sketch together. It is where a rule is read, hidden or removed.
+
+**Name and shape sections (SRC-41).** Testers looked for the sketch's name in its properties, beside its rules, so the panel now starts with a Name field. A polygon also keeps its number of sides and width there: selecting it shows a small Polygon section, so a count typed wrong while drawing is fixed without drawing again.
```
