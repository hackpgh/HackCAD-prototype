---
id: SCR-ASM-03.CR-3
target: SCR-ASM-03
kind: revision
version: pending
date: 2026-12-30
issue: "#120"
summary: "as built (#120): the wires of the wiring list are listed by colour, each counted once however often its parts are placed"
pins: [definition@0.12.4]
from: f58fc923b6b5
to: 5995dcc63ec5
---

## Clauses

@ E4 edit
~ Cables and belts | belts of the [-library-]{+library, wires of the wiring list+} | "Cables and belts" with the length to buy and the spare that is included; {+wires are one line for each colour, such as "Red wire" with how many, and "Not known" when none of them has a length; +}there are no cables in HackCAD yet (#123)
@ S5 insert after S3
+ state wires: some wires have no length, or a part with wires is placed more than once → a line below the lists, on paper too: "Wires without a length, as a pin is not in the model: 2" and "Placed more than once, with wires counted for one: Lamp"

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -50,3 +50,3 @@
       HStack(spacing: 8) { Text("Cables and belts").font(.headline); Callout(4) }
-      TableWidget(columns: ["Qty", "Name", "Length to buy", "Spare included"], rows: [[1, "GT2 belt 6 mm, open", "1,450 mm", "5%"], [1, "Pan motor cable", "1,210 mm", "10%"]]).frame(maxWidth: .infinity).id("E4")
+      TableWidget(columns: ["Qty", "Name", "Length to buy", "Spare included"], rows: [[1, "GT2 belt 6 mm, open", "1,450 mm", "5%"], [4, "Red wire", "1,210 mm", "10%"]]).frame(maxWidth: .infinity).id("E4")
     }
```
