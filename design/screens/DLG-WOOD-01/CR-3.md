---
id: DLG-WOOD-01.CR-3
target: DLG-WOOD-01
kind: correction
version: 0.17.3
date: 2026-12-27
issue: "#371"
summary: "design audit (#371): woodworking screens, use cases and flow as built, the new criteria for measured sizes and refused cabinet sizes, the link of a printer value, decimals where a length is no whole 1/32 in, Space in Test fit"
pins: [definition@0.12.3]
from: c3c187e559c8
to: 82087ee0a42e
---

## Clauses

@ meta.satisfies
- [F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC5]
+ [F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC5, F-WOOD-4.AC6]
@ E3 edit
~ Panel list | a part of the cabinet is selected, as after OK | "Top", "Bottom", "Left side", "Right side", "Back", each with "Edit joint" and "Edit panel"; under them "Change size" and "Add [-drawers"-]{+drawers"; a selected part of a drawer adds its own row, and the second button edits the drawers once the cabinet has them+}
@ S2 edit
~ state too small: the inside would be 0 or less → [-red-]{+the+} field [-with-]{+is red and the reason above "OK" gives+} the smallest [-possible-]{+size+} [-size-]{+that works, such as "No room inside: the width must be more than 1.42 in"+}
@ I4 insert after I3
+ "Change size", or the button for the drawers once there are some → opens the tool of that step with its values; every panel and drawer follows, and a change made to one panel is kept

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -61,2 +61,3 @@
       FormRow("Sheet") { ComboBox(items: ["3/4 in birch plywood"], currentText: "3/4 in birch plywood") }
+      FormRow("") { PushButton("Other sheets") }
       FormRow("Front edge") { LineEdit("0 in") }
```
