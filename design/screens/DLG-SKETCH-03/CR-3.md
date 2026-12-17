---
id: DLG-SKETCH-03.CR-3
target: DLG-SKETCH-03
kind: clarification
version: 0.8.11
date: 2026-12-16
issue: "#178"
summary: "design audit: as built (#178): persona, flow, the search wait of the conflict card, the pending repair of the repair card"
pins: [definition@0.4.5]
from: f53cd3d2ab79
to: 6dad0b72f23b
---

## Clauses

@ S3 insert after S2
+ a large sketch: the ways out are looked for before the card opens, and the window waits for the search; for most clashes this is at once, for a few it lasts over half a second, and the geometry does not move meanwhile; the card opening with its first way at once, with the others worked out beside the window, is not built

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 It keeps clear of the red items and of the buttons over the canvas as far as there is room, follows them when the view moves, and stays inside the canvas. The rule in question stands in red in the rule list, without an eye or a bin, and is not counted.
+
+The card opens when the search for the ways out is done. The search leaves out what an earlier one remembered, so the card is the same whatever was done before. In a large sketch a few clashes take longer than half a second, and the window waits for them; showing the card with its first way at once is not built yet.
```
