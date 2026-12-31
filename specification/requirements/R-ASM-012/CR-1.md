---
id: R-ASM-012.CR-1
target: R-ASM-012
kind: correction
version: pending
date: 2026-12-31
issue: "#105"
summary: "As built (#105): the states count against the part that stays still, and a loose group has one free part; states without a part are left out of the totals"
from: 18377e2fc249
to: 435f59e292fe
---

## Clauses

@ C1 edit
~ A-ASM-1 MUST report each part as Placed with no free movement left, Free with all of them, and otherwise Partly placed with the list of directions that are [-free.-]{+free, all against the part that stays still; of a group of parts that hang together but not on that part, one is Free and the others are reported against it.+}
@ C3 edit
~ A-UI-1 MUST show the totals as "6 placed · 2 free", with "· 1 partly placed" when there are any, and {+without a state that no part has, and +}update them after each change.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,5 +2,5 @@
 
-- The assembly solver must report each part as Placed with no free movement left, Free with all of them, and otherwise Partly placed with the list of directions that are free.
+- The assembly solver must report each part as Placed with no free movement left, Free with all of them, and otherwise Partly placed with the list of directions that are free. The states are against the part that stays still. Of a group that hangs together but not on that part, one part is Free and takes the others along, and these are reported against it.
 - The viewport must draw placed parts solid, partly placed parts with an arrow for each free direction, and free parts with a dashed outline and the tag "free".
-- The app window must show the totals as "6 placed · 2 free", with "· 1 partly placed" when there are any, and update them after each change.
+- The app window must show the totals as "6 placed · 2 free", with "· 1 partly placed" when there are any, leave out a state that no part has, and update them after each change.
 - The assembly solver must move a dragged part only in its free directions, and must not move a placed part.
@@ -10,2 +10,4 @@
 
+The directions are counted at the place where a part stands. A part whose constraints prevent a movement only together, at just this place, is still reported as able to make it.
+
 **Verification.** GoogleTest for states and dragging; Qt Test and a grayscale screenshot for the look. The three states can be told apart in a black-and-white screenshot.
```
