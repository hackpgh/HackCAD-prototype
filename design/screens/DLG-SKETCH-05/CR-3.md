---
id: DLG-SKETCH-05.CR-3
target: DLG-SKETCH-05
kind: revision
version: pending
date: 2026-12-25
issue: 340
summary: "The chooser also takes a library part, with the side it is seen from: E3, S3, I3 (#340)"
pins: [definition@0.11.2]
from: a5e4e1044d97
to: 1151e9874d7a
---

## Clauses

@ meta.serves
- [F-SKT-10]
+ [F-SKT-10, F-SKT-13 (E3 S3 I3)]
@ meta.satisfies
- [F-SKT-10.AC3]
+ [F-SKT-10.AC3, F-SKT-13.AC5]
@ meta.source
- [SRC-15#p33, SRC-16#p7]
+ [SRC-44, SRC-15#p33, SRC-16#p7]
@ E3 insert after E2
+ Seen from | Top, Front, Side, with a picture of the outline each, and the tick "With inner edges" | above the two choices, only for a library part (S3)
@ S3 insert after S2
+ state library part: a card of the library rail (SCR-LIB-01) was dropped on the canvas of an open sketch → the question reads "How do you want to use the shape of Hex nut (metric) M3?", E3 is shown with the side chosen last, and E1 and E2 are the same two choices
@ I3 insert after I2
+ changing E3 changes both previews at once; choosing E1 or E2 for a library part puts the shape on the pointer to be placed (SCR-LIB-01.I5), starting at the drop point

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -27,2 +27,3 @@
       Text("How do you want to use this sketch?").bold()
+      HStack(spacing: 8) { Label("Library part, seen from:"); SegmentedControl(items: ["Top", "Front", "Side"], selection: "Top").frame(width: 160); CheckBox("With inner edges"); Callout(3) }.id("E3")
       HStack(alignment: .top, spacing: 10) {
```
