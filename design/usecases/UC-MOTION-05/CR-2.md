---
id: UC-MOTION-05.CR-2
target: UC-MOTION-05
kind: correction
version: pending
date: 2027-01-01
issue: 114
summary: "as built (#114): two single mechanisms instead of a pair as one part, one of a pair, another mounting pattern, and weight unknown without a colour"
pins: [definition@0.12.4]
from: ee32a037647e
to: 5c1244425dd8
---

## Clauses

@ T1 edit
~ The member [-drags-]{+inserts two of+} Lift-top mechanism, spring assist [-(pair)-]{+in+} [-onto the panel.-]{+Assembly.+}
@ S1 edit
~ The member [-snaps-]{+joins+} [-the-]{+each+} [-base plates-]{+mechanism+} to the [-frame;-]{+frame and to the panel;+} the mounting rules are shown (DLG-MOTION-06).
@ S3 edit
~ The member clicks Use [-the light-duty-]{+Lift-top+} mechanism,{+ light-duty; both are replaced,+} and the [-bar-]{+result+} [-turns-]{+is+} green.
@ X1 edit
~ S2 — the panel has no material → "Weight [-unknown.-]{+unknown"+} [-Set-]{+and "Set+} a material for Lift [-panel."-]{+panel.", without a colour; the member sets it or types the weight.+}
@ X3 insert after X2
+ S2 — one mechanism is in use and the range is stated for a pair → "Not clear", without a colour, and the panel says that one is missing.
@ X4 insert after X3
+ S3 — the other model has another mounting pattern → the new ones stand in the old place without joints, and the panel says to place and join them again.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Follows the coffee table tutorial, steps 12 and 13.
+Follows the coffee table tutorial, steps 12 and 13. A mechanism in the library is one piece; its range is stated for a pair. The mechanisms of the library are examples with made-up ranges.
```
