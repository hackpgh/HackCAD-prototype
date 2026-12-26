---
id: R-WOOD-003.CR-1
target: R-WOOD-003
kind: revision
version: pending
date: 2026-12-26
issue: "#75"
summary: "as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile"
from: abfa73735465
to: a5be5558815e
---

## Clauses

@ C3 replace
- A-DOC-1 MUST store on the part its stock, its grain direction and its finished size, and set its process to cut.
+ A-DOC-1 MUST make the part, its stock, its process cut and its first step in one command, keep the grain direction and the saw's values on that step, and work the finished size out when it is read.
@ C4 edit
~ A-EVAL-1 MUST refuse a part longer or wider than the largest piece of the stock in the way its grain runs, naming the size that is exceeded; a {+part of a stock without grain may lie either way until a direction is picked, and a +}stock that is glued up is not limited in width.
@ C6 edit
~ A-UI-1 MUST draw the rectangle from the drag,{+ or from the corner of the sheet when sizes are typed without one,+} accept typed sizes with Tab between them, and commit the part as one undoable step.
@ C8 insert after C7
+ A-UI-1 MUST open the step again with its sizes and grain to change, and keep the saw that the part was cut with.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Cut from stock makes a part from two sizes: drag a rectangle on the sheet and type the length and width, or type only a length on a board, whose width is known. The thickness is the stock's. The part becomes a step in the history, its sizes can be formulas, and it remembers its stock, grain and finished size even after more cuts and joints. It is marked cut. A part that is larger than the sheet or board is refused, with the size that is too large; panels glued from boards are not limited in width. Without a stock, the tool asks for one first.
+**Requirement.** Cut from stock makes a part from two sizes: drag a rectangle on the sheet and type the length and width, or type only a length on a board, whose width is known. The thickness is the stock's. The part becomes a step in the history, its sizes can be formulas, and it remembers its stock, grain and finished size even after more cuts and joints. It is marked cut. A part that is larger than the sheet or board is refused, with the size that is too large; panels glued from boards are not limited in width. Without a stock, the tool asks for one first. The step can be opened again in the history to change it.
 
@@ -4,2 +4,4 @@
 
-**Verification.** GoogleTest for the feature, Qt Test for the drag.
+**As built (#75).** The step is `stock_cut` (M-FEAT-1): `length` and `width` accept formulas, the corner and the angle are plain numbers. The thickness is not kept on it, so a stock that is measured again changes the part. The view `stock_cuts` gives the finished size, from the bounding box along the part's own directions. Panels glued from boards come with R-WOOD-010; until then every part is limited to the width of its stock. A part whose grain would run past the sheet is refused, not turned without a word.
+
+**Verification.** GoogleTest for the feature, Qt Test for the drag. The tenon of TC-4 is an extrude until joints exist.
```
