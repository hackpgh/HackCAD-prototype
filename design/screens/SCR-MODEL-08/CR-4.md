---
id: SCR-MODEL-08.CR-4
target: SCR-MODEL-08
kind: correction
version: pending
date: 2026-12-28
issue: "#83"
summary: "as built (#83): router bases shelf with screws and holes on the cards, Measure from my plate with holes on a bolt circle or by place, and the Pattern list of the Hole tool"
pins: [definition@0.12.3]
from: 770db81e05e8
to: d6017ad026d2
---

## Clauses

@ E5 edit
~ Position | how many holes are placed, with a cross that takes them away, and X and Y in mm of the last one, measured from the project's origin as seen on the face; {+a pattern (E8) is placed about the middle of a round edge and stays there; for a single hole +}sketch points and[- "Centred on"-] a round edge are not in the panel yet | each click on the same flat face adds a position, and several positions make one step; a click on another face starts again there.
@ E8 replace
- Pattern from a part | a library part's hole pattern | places all holes of that pattern; not in the panel yet.
+ Pattern | None, or a router base of the library, the member's own measured plates among them | only in projects whose shelves have Router bases; places all holes of that pattern at once about the middle of the round edge, or the point, that is clicked, and fills in the hole size; it cannot be turned.

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -64,3 +64,2 @@
       }
-      HStack(spacing: 6) { Text("Pattern from a part: not in the panel yet").font(.caption).foregroundStyle(.secondary).id("E8"); Callout(8) }
       Spacer()
@@ -86,2 +85,10 @@
   }
+  StatePanel(caption: "Woodworking: all holes of a router base at once", width: 640) {
+    FormLayout {
+      FormRow("Screw:") { ComboBox(items: ["#8"], currentText: "#8") }
+      FormRow("Position:") { Text("4 holes, one step · follows the round edge") }
+      FormRow("Pattern:") { ComboBox(items: ["None", "Router base Milwaukee, 5 1/2 in circle"], currentText: "Router base Milwaukee, 5 1/2 in circle"); Callout(8) }.id("E8")
+    }
+    .frame(width: 440)
+  }
 }
```
