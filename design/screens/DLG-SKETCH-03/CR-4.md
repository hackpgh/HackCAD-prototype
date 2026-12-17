---
id: DLG-SKETCH-03.CR-4
target: DLG-SKETCH-03
kind: revision
version: 0.8.14
date: 2026-12-17
issue: "#177"
summary: "as built (#177): the conflict card opens with the first way out and the other ways are looked for beside the window (R-SKT-023 C8 and TC-7, DLG-SKETCH-03 E7 and S3, A-API-1 P19 views read apart, A-UI-1 the card as LatestJob's second user)"
pins: [definition@0.4.5]
from: 6dad0b72f23b
to: 4f43346a097b
---

## Clauses

@ E7 insert after E6
+ Search note | "Looking for other ways…" in small grey letters, where E6 comes | stands there while the ways after the first are looked for; when they are all found, E6 takes its place, or it says "No other rule can go instead" when there are none; it takes no focus
@ S3 replace
- a large sketch: the ways out are looked for before the card opens, and the window waits for the search; for most clashes this is at once, for a few it lasts over half a second, and the geometry does not move meanwhile; the card opening with its first way at once, with the others worked out beside the window, is not built
+ state looking for other ways: the card opens with its first way out as soon as that is found, and E7 says that the others are looked for beside the window, which does not wait; the geometry does not move meanwhile, a choice or Esc ends the search, and the ways that come are added without moving the focus; in a large sketch a few clashes take longer than half a second before even the first way is found

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,2 @@
 
-The card opens when the search for the ways out is done. The search leaves out what an earlier one remembered, so the card is the same whatever was done before. In a large sketch a few clashes take longer than half a second, and the window waits for them; showing the card with its first way at once is not built yet.
+The card opens as soon as the first way out is found; the other ways are looked for beside the window, and a small grey line says so where "Remove another rule instead" comes when they are there. Nothing in the sketch changes meanwhile, and a choice made before the search ends stops it. The search leaves out what an earlier one remembered, so the card ends with the same ways in the same order whatever was done before. In a large sketch a few clashes still take longer than half a second before the first way is found, and the window waits for those.
```
