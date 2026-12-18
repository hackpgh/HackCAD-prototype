---
id: SCR-MODEL-06.CR-2
target: SCR-MODEL-06
kind: correction
version: 0.12.3
date: 2026-12-18
issue: "#40"
summary: "as built (#40): badges beside the middle of each edge; Flip side per group; a size that fits is offered; Same as takes a group, a parameter is typed in the size; all picked edges turn red; the tests are named; R-FEAT-010 TC-3's last part is not met"
pins: [definition@0.7.0]
from: a1f8e015b3d4
to: 8f472fd4192b
---

## Clauses

@ E1 edit
~ Group row | [-letter,-]{+letter badge in the group's+} colour, number of edges, value | "A · 8 edges [-·-]{+·"+} [-r_top-]{+and the size field, "r_top+} = 12"; {+a +}click [-to-]{+on+} [-make-]{+the badge makes+} it the active group.{+ Above the rows, Fillet and Chamfer switch the kind of the step.+}
@ E3 edit
~ Same as | per group: {+"—" or +}another group[- or a parameter-] | shows "= A" [-and-]{+in+} [-locks-]{+place of+} the [-value.-]{+size field; a parameter is typed by its name in the size field.+}
@ E9 edit
~ Edge badges | group letter [-on-]{+beside the middle of+} each picked edge in the [-viewport-]{+viewport, the edge drawn in the group's colour+} | drag a badge to move its edge to another group.
@ S2 edit
~ too large: the {+picked +}edges [-concerned-]{+and the ghost+} are red and the card reads "Too large for this [-edge-]{+edge:+} [-·-]{+5 mm on <edge>, which has room for 3 mm beside it.+} Try 1.5 [-mm".-]{+mm."; Enter does nothing.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -18,3 +18,3 @@
           HStack(spacing: 6) { Circle().fill(.blue).frame(width: 10, height: 10); Text("A · 8 edges ·").bold().frame(width: 78); LineEdit("r_top = 12").state(.focused).frame(width: 104) }
-          HStack(spacing: 6) { Text("Same as:").frame(width: 94); ComboBox(items: ["—", "B", "Parameter"], currentText: "—").frame(width: 104) }
+          HStack(spacing: 6) { Text("Same as:").frame(width: 94); ComboBox(items: ["—", "B"], currentText: "—").frame(width: 104) }
         }
@@ -26,3 +26,3 @@
           HStack(spacing: 6) { Circle().fill(.green).frame(width: 10, height: 10); Text("B · 4 edges ·").frame(width: 78); LineEdit("= A").disabled().frame(width: 104) }
-          HStack(spacing: 6) { Text("Same as:").frame(width: 94); ComboBox(items: ["—", "A", "Parameter"], currentText: "A").frame(width: 104) }.id("E3")
+          HStack(spacing: 6) { Text("Same as:").frame(width: 94); ComboBox(items: ["—", "A"], currentText: "A").frame(width: 104) }.id("E3")
         }
```
