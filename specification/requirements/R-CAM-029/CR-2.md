---
id: R-CAM-029.CR-2
target: R-CAM-029
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): a copy has no directions or scales either; a shared profile that is not the one the member started from is replaced only after showing it, and no earlier version is overwritten"
from: ca9ef4d1110d
to: 7fd3ba2175d2
---

## Clauses

@ C4 replace
- A-UI-1 MUST NOT copy travel or an air-cut confirmation from another machine.
+ A-UI-1 MUST NOT copy travel, the directions and scales of the axes, or an air-cut confirmation from another machine, and MUST say that the commands for a bit change are copied and that the air-cut test does not test them.
@ C11 replace
- A-PROF-1 MUST keep the earlier version when a shared profile is replaced.
+ A-PROF-1 MUST keep every earlier version when a shared profile is replaced, and MUST NOT replace one that differs from the one the member's profile was made from before the member has seen its version and agreed.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** all three travels are empty, and the air-cut test is outstanding.
+**Then** all three travels are empty, every axis has its plain direction and a scale of 1, and the air-cut test is outstanding.
--- a/TC-4.md
+++ b/TC-4.md
@@ -12,2 +12,2 @@
 
-**Then** the first is refused with what is missing; the others are offered to a second member, the first version is kept, and the change of travel is listed with name and date.
+**Then** the first is refused with what is missing; the others are offered to a second member, the first version is kept, and the change of travel is listed with name and date. When the shared file was changed by hand or by somebody else meanwhile, the second is refused until the member agrees to replace that one.
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The app window must ask in this order for a starting template or a machine to copy, travel in X, Y and Z, units and maximum feeds, the spindle's range and who starts the spindle, the way bits are changed and Z is measured again, and probe support.
-- The app window must show empty fields for values that are not known, must not suggest a travel, and must not copy travel or an air-cut confirmation from another machine.
+- The app window must show empty fields for values that are not known, must not suggest a travel, and must not copy travel, the directions and scales of the axes, or an air-cut confirmation from another machine. It must say that the commands for a bit change are copied and that the air-cut test does not test them.
 - The profile store must refuse a travel outside 10 to 5000 mm or a feed outside 1 to 50000 mm/min, and must show the value in the other unit to expose a mistake between inches and mm.
@@ -7,3 +7,3 @@
 - The profile store must save a profile to the space library only when it is Ready, with the member's name and the date, and must let a profile that is Not ready be kept in the member's own library.
-- The profile store must keep the earlier version when a shared profile is replaced, and must show who changed what.
+- The profile store must keep every earlier version when a shared profile is replaced, and must show who changed what. It must not replace one that differs from the one the member's profile was made from before the member has seen its version and agreed.
 
```
