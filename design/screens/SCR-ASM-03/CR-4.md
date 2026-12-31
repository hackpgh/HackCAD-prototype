---
id: SCR-ASM-03.CR-4
target: SCR-ASM-03
kind: correction
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): cables and cable chains have a line each in the parts list"
pins: [definition@0.12.4]
from: 5995dcc63ec5
to: b9fd3aa2ef96
---

## Clauses

@ E4 edit
~ Cables and belts | belts of the library, [-wires-]{+wires, cables and cable chains+} of the wiring list | "Cables and belts" with the length to buy and the spare that is included; wires are one line for each colour, such as "Red wire" with how many, and "Not known" when none of them has a length; [-there-]{+a cable and a cable chain+} are [-no-]{+a+} [-cables-]{+line+} [-in-]{+each,+} [-HackCAD-]{+by+} [-yet (#123)-]{+name+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -50,3 +50,3 @@
       HStack(spacing: 8) { Text("Cables and belts").font(.headline); Callout(4) }
-      TableWidget(columns: ["Qty", "Name", "Length to buy", "Spare included"], rows: [[1, "GT2 belt 6 mm, open", "1,450 mm", "5%"], [4, "Red wire", "1,210 mm", "10%"]]).frame(maxWidth: .infinity).id("E4")
+      TableWidget(columns: ["Qty", "Name", "Length to buy", "Spare included"], rows: [[1, "GT2 belt 6 mm, open", "1,450 mm", "5%"], [4, "Red wire", "1,210 mm", "10%"], [1, "Motor cable", "1,050 mm", "10%"], [1, "Cable chain for Carriage on Rail, 36 links", "360 mm", ""]]).frame(maxWidth: .infinity).id("E4")
     }
```
