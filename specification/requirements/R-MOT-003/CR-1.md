---
id: R-MOT-003.CR-1
target: R-MOT-003
kind: revision
version: pending
date: 2026-12-30
issue: 109
summary: "as built (#109): when whole teeth do not give the ratio, the pair within 0.005 or the nearest is used and both ratios are said; at most 200 teeth; the pinion is dragged while the gear panel is open"
from: d31de822ef8b
to: a0833a733391
---

## Clauses

@ C3 edit
~ A-MOT-1 MUST, when the distance is free, use the smallest pinion of 20 teeth or more that gives a whole number of teeth for the large [-gear.-]{+gear, and when no pinion of up to 60 teeth does, the smallest one whose ratio is within 0.005 of it or else the nearest, and say both ratios.+}
@ C6 edit
~ A-MOT-1 MUST refuse a gear with fewer than 12{+ or more than 200+} teeth, and a ratio that is not between 1 : 1 and 10 : 1 for one pair.
@ C9 edit
~ A-UI-1 MUST keep the distance between centres fixed while the pinion is dragged around the large [-gear.-]{+gear with the gear panel open.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** Medium and the ratios 3 : 1, 2.5 : 1 and 7 : 3.
+**Given** Medium and the ratios 3 : 1, 2.5 : 1, 7 : 3 and 3.14159 : 1.
 
@@ -12,2 +12,2 @@
 
-**Then** they have 20 and 60, 20 and 50, and 21 and 49 teeth, at 40, 35 and 35 mm.
+**Then** they have 20 and 60, 20 and 50, and 21 and 49 teeth, at 40, 35 and 35 mm; the last has 21 and 66 teeth, the smallest pair whose ratio is within 0.005 of it, and says 3.143 : 1 instead of 3.142 : 1.
--- a/prose.md
+++ b/prose.md
@@ -3,10 +3,10 @@
 - The motion engine must use module 0.8 for Fine, 1.0 for Medium and 1.5 for Coarse, with a pressure angle of 20 degrees, and must take the backlash from the printer profile's running clearance.
-- The motion engine must, when the distance is free, use the smallest pinion of 20 teeth or more that gives a whole number of teeth for the large gear.
+- The motion engine must, when the distance is free, use the smallest pinion of 20 teeth or more that gives a whole number of teeth for the large gear, and when no pinion of up to 60 teeth does, the smallest one whose ratio is within 0.005 of it or else the nearest, and say both ratios.
 - The motion engine must set the distance between centres to module x (teeth 1 + teeth 2) / 2.
 - The motion engine must, when the distance is fixed by two shafts, use the tooth counts that meet both the distance and the ratio, and otherwise offer the two nearest ratios at this tooth size and every other tooth size that fits, without changing anything by itself.
-- The motion engine must refuse a gear with fewer than 12 teeth, and a ratio that is not between 1 : 1 and 10 : 1 for one pair.
+- The motion engine must refuse a gear with fewer than 12 or more than 200 teeth, and a ratio that is not between 1 : 1 and 10 : 1 for one pair.
 - The motion engine must let module, pressure angle (14.5 to 25 degrees), backlash and tooth counts be changed under More, and must keep both gears at the same module and pressure angle.
-- The app window must keep the distance between centres fixed while the pinion is dragged around the large gear.
+- The app window must keep the distance between centres fixed while the pinion is dragged around the large gear with the gear panel open.
 
-**Rationale.** Ratio first, engineering terms later (UF-12). The 12 teeth are the printable minimum in SRC-27#p14. **Assumed:** the modules for Fine and Coarse, the 20-tooth start, and the largest ratio.
+**Rationale.** Ratio first, engineering terms later (UF-12). The 12 teeth are the printable minimum in SRC-27#p14. **Assumed:** the modules for Fine and Coarse, the 20-tooth start, the largest ratio and the 200 teeth.
 
```
