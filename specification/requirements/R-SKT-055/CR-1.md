---
id: R-SKT-055.CR-1
target: R-SKT-055
kind: correction
version: 0.20.3
date: 2026-12-21
issue: "#299"
summary: "as built (#299): rulers only while the view looks straight at the plane, plates behind the texts, names in the text colour, no unit, and what gives way at the ends of an edge"
from: 968c9fb2123e
to: 55814423e95d
---

## Clauses

@ C1 edit
~ A-REND-1 MUST label, while a sketch is open, the vertical grid lines along the bottom edge of the sketch view with their coordinate along the sketch's x axis and the horizontal grid lines along the left edge with their coordinate along its y axis, each label centred on its line with a 5 px tick, in the project's units written as dimensions [-are,-]{+are but without the unit,+} and measured from the sketch's origin (R-SKT-056, the plane's own 0,0 until one is [-set).-]{+set); each edge takes the axis whose lines stand on it, so a view turned by a quarter or from the other side is labelled too, and while the view does not look straight at the plane there are no rulers.+}
@ C2 edit
~ A-REND-1 MUST label the line through the origin always and every n-th line from it, n being the smallest of 1, 2, 5, 10, 20, 50 and 100 steps of the grid that puts labelled lines at least 48 px apart on screen at 100 % interface scale (96 px at 200 %) and at least 12 px wider apart than the widest label along that edge, so that no two labels [-touch.-]{+touch; an n whose labels the units cannot write exactly is passed over, a line too near the end of an edge for its label has neither label nor tick, and the label of the origin moves in from the end instead.+}
@ C3 edit
~ A-REND-1 MUST change n only when the labelled lines would come within 48 px of each other, and go back to a smaller n when they are 56 px apart or [-more.-]{+more and at least 20 px wider apart than the widest label; when the step of the grid itself changes, n is chosen anew.+}
@ C4 edit
~ A-REND-1 MUST write the labels in 11 px type at 100 % interface scale, growing with it, in the text colour of the [-look,-]{+look on a plate of the canvas colour, 90 % opaque,+} with a minus sign for a negative value, keeping each label inside the view and outside the 18 px corner where the edges meet.
@ C5 edit
~ A-REND-1 MUST name the sketch's axes at the far ends of the rulers, X at the right end of the bottom ruler and Y at the top of the left ruler on the Top plane, X and Z on the Front plane, Y and Z on the Right plane, and x and y on a [-face.-]{+face; the names are bold and in the text colour, and a capital is used only for an axis that is the project's own line through its origin.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-**Then** the line through the origin reads 0, the line one step to the right of it reads that step in the project's units written as a dimension is, a line below it reads with a minus sign, the axes are named X and Y on the Top plane, X and Z on the Front plane, Y and Z on the Right plane and x and y on the face, and the left and bottom labels are on the lines of their own direction.
+**Then** the line through the origin reads 0, the first labelled line to the right of it, two or five steps away, reads that distance in the project's units written as a dimension is but without the unit, the lines below and to the left of it read with a minus sign, the axes are named X and Y on the Top plane, X and Z on the Front plane, Y and Z on the Right plane and x and y on the face, and the left and bottom labels are on the lines of their own direction.
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** an open sketch with its bodies shown and hidden, at 100 % and at 200 % interface scale, in the light, dark and high contrast looks.
+**Given** an open sketch with its bodies shown and hidden, at 100, 125, 150 and 200 % interface scale, in the light, dark and high contrast looks.
 
```
