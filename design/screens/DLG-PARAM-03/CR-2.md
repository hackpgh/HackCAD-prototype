---
id: DLG-PARAM-03.CR-2
target: DLG-PARAM-03
kind: correction
version: 0.7.1
date: 2026-12-15
issue: "#23"
summary: "as built (#23): scopes, outside values and sets of parameters, with the panel and the paste window"
pins: [definition@0.4.0]
from: 61bc9ac078d1
to: 26f8d137f8dc
---

## Clauses

@ E3 edit
~ Choice on a clash | Keep mine · Use theirs · Add as a new {+name, below each other, with a field for the new +}name | shown [-on-]{+below+} a name that already exists with another value; Keep mine is selected
@ S1 edit
~ state missing name: a formula uses a name that is in neither project → {+a line below +}the [-row-]{+rows+} says "Needs wall; it will be added as the number 1.2"
@ S3 insert after S2
+ state clash: the project has the name with another value → the row says "Yours is 25 mm"; grid_2 is suggested as the new name
@ S4 insert after S3
+ state own name: a formula uses a name that the project has and the set does not bring → a line below the rows says "Uses the wall of this project"
@ S5 insert after S4
+ state not here: a formula uses a value of a printer or stock that the project does not have → a line below the rows says "printer.slip is not in this project; formulas get its value 0.2 mm instead"
@ S6 insert after S5
+ state refused: the set cannot be added with these choices → the reason is above the buttons; Add is disabled
@ I1 edit
~ entry: Paste [-set, or Copy -]set [-▸-]{+in+} [-To another project-]{+SCR-PARAM-01+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -12,3 +12,10 @@
         Text("grid").frame(width: 100, alignment: .leading); Text("42").frame(width: 50, alignment: .leading)
-        HStack(spacing: 10) { RadioButton("Keep mine", checked: true); RadioButton("Use theirs"); RadioButton("Add as a new name") }.id("E3"); Callout(3)
+        Text("Yours is 25 mm").foregroundStyle(.secondary)
+      }
+      HStack(spacing: 8) {
+        VStack(alignment: .leading, spacing: 4) {
+          RadioButton("Keep mine", checked: true)
+          RadioButton("Use theirs")
+          HStack(spacing: 8) { RadioButton("Add as a new name"); LineEdit("grid_2").frame(width: 200) }
+        }.padding(.leading, 16).id("E3"); Callout(3)
       }
```
