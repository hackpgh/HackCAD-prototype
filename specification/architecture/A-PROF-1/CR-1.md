---
id: A-PROF-1.CR-1
target: A-PROF-1
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 2e6acf031859
to: 8b5b0f9772cd
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Profiles ship with the app. A space can override them from a shared folder, and a user from their own folder; the nearest one wins field by field. Version 1 ships the Prusa MK4, the Bambu P1S with AMS, the Shapeoko 3 XL, and the Genmitsu as a machine that cannot post until its travel has been entered. The Genmitsu profile changes tools inside a job, because the space's own controller re-measures Z with a bitsetter (SRC-31).
+Profiles ship with the app. A space can override them from a shared folder, and a user from their own folder; the nearest one wins field by field. Version 1 ships the Prusa MK4, the Bambu P1S with AMS and the Shapeoko 3 XL. The space adds its other machines with the setup wizard; the Genmitsu waits until its controller is written (SRC-32).
 
```
