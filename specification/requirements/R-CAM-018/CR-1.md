---
id: R-CAM-018.CR-1
target: R-CAM-018
kind: revision
version: pending
date: 2026-12-31
issue: 94
summary: "as built (#94): sentences for a half turn, for a blank that stays and for a first setup from below; the left edge is marked too for a turn on Y; the sheet is a preview until #96"
from: 18d29700b4b6
to: 82e64c84a71f
---

## Clauses

@ C1 edit
~ A-REND-1 MUST show the blank turning about the chosen axis in 1 to 2 s with its front edge [-marked.-]{+marked, and for a turn on Y its left edge as well.+}
@ C6 insert after C5
+ A-CAM-1 MUST produce a sentence of the same kind for a blank that is turned half round on the table, for one that stays as it lies, and for a first setup that cuts the underside.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The viewport must show the blank turning about the chosen axis in 1 to 2 s with its front edge marked, and must repeat the animation on request.
+- The viewport must show the blank turning about the chosen axis in 1 to 2 s with its front edge marked, and for a turn on Y its left edge as well, and must repeat the animation on request.
 - The app window must show three still pictures instead when the system asks for reduced motion.
@@ -6,4 +6,5 @@
 - The app window must show the same sentence in the panel and on the setup sheet, and the result of the pin check beside it.
+- The toolpath engine must produce a sentence of the same kind for a blank that is turned half round on the table, for one that stays as it lies, and for a first setup that cuts the underside.
 
-**Rationale.** A two-sided job most often fails at the machine because the blank was turned the wrong way (SRC-20#p26). One sentence from one source cannot contradict itself.
+**Rationale.** As built (#94), Replay is in the panel, the part stays where it is and is drawn faint while the blank turns over it, and the setup sheet is a preview on the screen, marked NOT READY TO RUN; it is printed with the rest of the sheet (R-CAM-023 and later). A two-sided job most often fails at the machine because the blank was turned the wrong way (SRC-20#p26). One sentence from one source cannot contradict itself.
 
```
