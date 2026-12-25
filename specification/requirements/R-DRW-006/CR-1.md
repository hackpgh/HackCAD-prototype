---
id: R-DRW-006.CR-1
target: R-DRW-006
kind: revision
version: pending
date: 2026-12-25
issue: "#69"
summary: "as built (#69): where the section view starts and which way its offset goes, picking a face, what the chip and Done do; how Section and Detail are placed on a sheet, which way a section looks, what is refused, what goes with a removed view, and the two answers to the hint on hidden depths"
from: 04a54e965a2a
to: 738623db1aaf
---

## Clauses

@ meta.design
- [SCR-DRAW-01.S5, SCR-DRAW-01.I5]
+ [SCR-DRAW-01.S5, SCR-DRAW-01.I5, SCR-DRAW-01.I8, SCR-DRAW-01.I9]
@ C2 edit
~ A-DRW-1 MUST hatch cut faces with lines at 45°, 3 mm apart on paper, [-and -]turn the hatching to 135° for [-the neighbouring-]{+a+} body [-in-]{+that+} [-an-]{+touches+} [-assembly.-]{+one hatched at 45°, and shift it by half the pitch for a third that touches both.+}
@ C5 edit
~ A-DRW-1 MUST move the cut with its view's geometry, so that a section through {+a corner or through +}the centre of a hole stays through it when {+that moves; when it is gone, +}the [-hole-]{+cut+} [-moves.-]{+stays where it was last.+}
@ C6 edit
~ A-DRW-1 MUST refuse a line that does not cross the part, with "The line does not cross the [-part".-]{+part", and a circle with nothing in it, with "There is nothing to show inside the circle".+}
@ C7 edit
~ A-DRW-1 MUST leave {+the +}fasteners and shafts{+ of the parts library+} uncut when a section runs along their axis.
@ C8 insert after C7
+ A-DRW-1 MUST let the place of the section decide which way it looks: in third angle the section stands on the side it is seen from, in first angle beyond the part.
@ C9 insert after C8
+ A-DRW-1 MUST take a section or a detail only from a flat view or from a section, and refuse an isometric view and a detail.
@ C10 insert after C9
+ A-DRW-1 MUST remove the sections and details taken from a view, with their dimensions, when that view is removed.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: Direction, refusals, removal
+verifies: [C6, C8, C9, C10]
+---
+
+GoogleTest.
+
+**Given** a sheet of a part in third angle, and one in first angle,
+**when** a section is placed on either side of the same line, a section is asked of the isometric view and of a detail, a circle is drawn beside the part, and the view a section was taken from is removed,
+**then** the section looks away from its place in third angle and the other way in first angle; each wrong view and the empty circle are refused with the reason; and the section and its dimensions go with the view.
```
