---
id: R-CAM-022.CR-3
target: R-CAM-022
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the G-code files exist, so the CAM tab offers them, their moves between the cuts are simulated, and posting asks for the grip"
from: 07882c47cf40
to: cccd12efc39b
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -11,3 +11,3 @@
 
-**As built.** A clamp is a box with its place on the blank, its two sizes and its height; a new one starts at 40 x 20 mm and 15 mm above the blank, which is a start to type over and not the size of a real clamp. Placed clamps need no confirmation unless one stands on a registration pin, and the text says that only the member can tell whether they hold tight. The jaws are 100 x 25 mm until other sizes are typed, and count as 50 mm thick (**assumed**); a surface within 0.5 mm of a jaw counts as touching it. What the vise looks like below its jaws is not known. The contact is measured on the blank as cast or as delivered; when the setup itself cuts at the jaws, a reason says that this is not counted. The job tells whether each setup is confirmed, and posting (#96) asks it.
+**As built.** A clamp is a box with its place on the blank, its two sizes and its height; a new one starts at 40 x 20 mm and 15 mm above the blank, which is a start to type over and not the size of a real clamp. Placed clamps need no confirmation unless one stands on a registration pin, and the text says that only the member can tell whether they hold tight. The jaws are 100 x 25 mm until other sizes are typed, and count as 50 mm thick (**assumed**); a surface within 0.5 mm of a jaw counts as touching it. What the vise looks like below its jaws is not known. The contact is measured on the blank as cast or as delivered; when the setup itself cuts at the jaws, a reason says that this is not counted. The job tells whether each setup is confirmed, and posting refuses a job with a setup that is not (#96).
 
```
