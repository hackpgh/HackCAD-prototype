---
id: SCR-ASM-03.CR-2
target: SCR-ASM-03
kind: revision
version: pending
date: 2026-12-30
issue: 104
summary: "as built (#104): no group for parts without a process, as every body has one; parts that are not counted are named, and the page count is at the top right"
pins: [definition@0.12.4]
from: fc4d15b652b6
to: f58fc923b6b5
---

## Clauses

@ E1 edit
~ Groups | [-process chips-]{+processes+} | Print, Cut, Laser, CNC, Cast and [-Buy;-]{+Buy, each with its word and a chip;+} empty groups are left out
@ E2 edit
~ Rows | parts and library data | [-Quantity,-]{+"Qty",+} [-name,-]{+"Name",+} size or cut length, [-material-]{+"Material"+} [-and-]{+and, where a part has one, the+} supplier [-part-]{+part; equal parts are added through all sub-assemblies+}
@ E3 edit
~ Cut list | stock parts | [-Beside-]{+"Cut list" beside+} the Cut [-group,-]{+group:+} [-with-]{+stock,+} [-lengths-]{+length+} in project units{+ and pieces+}
@ E4 replace
- Cables and belts | electronics and motion | Lengths to buy, including the spare
+ Cables and belts | belts of the library | "Cables and belts" with the length to buy and the spare that is included; there are no cables in HackCAD yet (#123)
@ E5 replace
- Print, PDF, CSV | - | Letter or A4
+ Print, PDF, CSV | - | "Print", "PDF" and "CSV", and at the left "Letter" or "A4"; at the top right is on how many pages it prints
@ S2 edit
~ state empty: no parts to make or buy → "Reference parts are never listed. Add a part to make or [-buy."-]{+buy."; Print, PDF and CSV are off+}
@ S3 insert after S2
+ state left out: a drawn part is not placed while others are, or a part has no shape now → a line below the lists, on paper too: "Not counted, as it is not placed in the assembly: Knob"
@ S4 insert after S3
+ state late: the project changed → the old list stays until the new one is there, and Print, PDF and CSV are off until then
@ I1 edit
~ entry: Print BOM in the toolbar{+ of Assembly; the list follows the project while it is open+}
@ S1 delete
- state undecided: parts without a process → "Not decided" first, with chips to set it

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -20,3 +20,3 @@
   VStack(alignment: .leading, spacing: 14) {
-    HStack { Text("camera slider").font(.title2); Spacer(); Text("Bill of materials · Page 1 of 1").foregroundStyle(.secondary) }
+    HStack { Text("camera slider").font(.title2); Spacer(); Text("Prints on 1 page").foregroundStyle(.secondary) }
     HStack(alignment: .top, spacing: 8) {
```
