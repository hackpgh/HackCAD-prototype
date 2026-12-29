---
id: R-DRW-011.CR-1
target: R-DRW-011
kind: correction
version: pending
date: 2026-12-28
issue: "#87"
summary: "as built (#87): what gets no symbol and that the tool says so, which frames are refused, the diameter sign for every axis, and the standard named on the sheet"
from: ab99815bcb2d
to: 51a7825e0ab0
---

## Clauses

@ C4 edit
~ A-DRW-1 MUST draw the frame with the symbol, the value, with ⌀ before it for the [-position-]{+position, perpendicularity or parallelism+} of an axis, and up to three datum letters.
@ C7 insert after C6
+ A-DRW-1 MUST refuse perpendicularity to a first datum that the face is not square to, parallelism to one it is not parallel to, a runout whose first datum is not a round face, and a datum that is the face itself or is in the frame twice.
@ C8 insert after C7
+ A-DRW-1 MUST name in small text on a sheet with frames or datums the standard they follow, "Geometric tolerances and datums: ASME Y14.5-2018".

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: What nobody could measure
+verifies: [C7, C8]
+---
+
+GoogleTest.
+
+**Given** a plate with datum A on its bottom and datum B on a long side,
+**when** the test asks for perpendicularity of the top to A, parallelism of the top to B, runout of the top to A, and position of the bore to A and A,
+**then** each is refused with its reason and nothing changes; the sheet says "Geometric tolerances and datums: ASME Y14.5-2018".
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** A face, or the axis of a hole or shaft, can be a datum, labelled A, B, C and so on (I, O and Q are skipped). Six geometric tolerances are offered: flatness and circularity, which stand alone, and perpendicularity, parallelism, position and runout, which need at least one datum. Only those that make sense for the picked face can be chosen. The frame shows the symbol, the value (with ⌀ when the position of an axis is meant) and up to three datum letters. The value must be more than zero. If the face or a datum disappears, the frame turns amber and is left out of exports until it is repaired.
+**Requirement.** A face, or the axis of a hole or shaft, can be a datum, labelled A, B, C and so on (I, O and Q are skipped). Six geometric tolerances are offered: flatness and circularity, which stand alone, and perpendicularity, parallelism, position and runout, which need at least one datum. Only those that make sense for the picked face can be chosen. The frame shows the symbol, the value (with ⌀ when an axis is meant) and up to three datum letters. The value must be more than zero. A frame that could not be measured is refused with a sentence that says why: perpendicularity to a datum the face is not square to, or a runout with a flat first datum. Small text on the sheet names the standard. If the face or a datum disappears, the frame turns amber and is left out of exports until it is repaired.
 
-**Rationale.** MC-4 asks for "basic GD&T symbols" and is a Should; the set of six is assumed. Symbols and frames follow ASME Y14.5 (ISO 1101 uses the same ones).
+**Rationale.** MC-4 asks for "basic GD&T symbols" and is a Should; the set of six is assumed. Symbols and frames follow ASME Y14.5 (edition of 2018); ISO 1101 uses the same symbols for these six.
 
```
