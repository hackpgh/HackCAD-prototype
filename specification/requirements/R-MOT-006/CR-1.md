---
id: R-MOT-006.CR-1
target: R-MOT-006
kind: revision
version: pending
date: 2026-12-30
issue: "#110"
summary: "As built: the belt drive with its slot and stock loop, the motor at a rail end and the belt of a link (#110)"
from: d97248c85e23
to: ca8d3fa4308f
---

## Clauses

@ meta.design
- [DLG-MOTION-02.E1, DLG-MOTION-02.E2, DLG-MOTION-02.E3, DLG-MOTION-02.E4, DLG-MOTION-02.E5, DLG-MOTION-02.E6, DLG-MOTION-02.S1, DLG-MOTION-02.S2, DLG-MOTION-02.S3]
+ [DLG-MOTION-02.E1, DLG-MOTION-02.E2, DLG-MOTION-02.E3, DLG-MOTION-02.E4, DLG-MOTION-02.E5, DLG-MOTION-02.E6, DLG-MOTION-02.E7, DLG-MOTION-02.E8, DLG-MOTION-02.S1, DLG-MOTION-02.S2, DLG-MOTION-02.S3, SCR-MOTION-02.E9]
@ C4 edit
~ A-MOT-1 MUST refuse a closed loop that needs a longer move than the idler's [-slot-]{+slot, which the member states,+} allows.
@ C5 edit
~ A-MOT-1 [-MUST-]{+MUST, for an open belt,+} add a belt clamp to the driven part, and the link from the motor to its slider, in the same undoable step.
@ C8 edit
~ A-MOT-1 MUST warn when fewer than 6 teeth of {+the motor pulley, or of +}a [-driven-]{+pulley+} [-pulley-]{+that turns a shaft,+} are in contact.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,6 +4,6 @@
 - The motion engine must, for an open belt, add 5% for clamping and round up to the next 50 mm for the length to buy.
-- The motion engine must, for a closed loop, choose the nearest stock length from the library and say how far, and which way, to move the idler, and must refuse a closed loop that needs a longer move than the idler's slot allows.
-- The motion engine must add a belt clamp to the driven part, and the link from the motor to its slider, in the same undoable step.
+- The motion engine must, for a closed loop, choose the nearest stock length from the library and say how far, and which way, to move the idler, and must refuse a closed loop that needs a longer move than the idler's slot, which the member states, allows.
+- The motion engine must, for an open belt, add a belt clamp to the driven part, and the link from the motor to its slider, in the same undoable step.
 - The motion engine must report pulleys that are not in one plane within 0.5 mm or not parallel within 0.5 degrees, with the offset.
-- The motion engine must report parts that the belt passes through, and must warn when fewer than 6 teeth of a driven pulley are in contact.
+- The motion engine must report parts that the belt passes through, and must warn when fewer than 6 teeth of the motor pulley, or of a pulley that turns a shaft, are in contact.
 - The motion engine must work out everything again when the pulleys move or their teeth change.
@@ -11,3 +11,3 @@
 
-**Rationale.** Two sources describe belts: a closed loop from stock lengths (SRC-16#p17) and an open belt clamped to the carriage (SRC-27#p13); both are kept. With 20-tooth pulleys, the 1,370 mm loop corresponds to 665 mm between centres. The 5% and the rounding to 50 mm are **assumed**: they reproduce the tutorial's 1,450 mm. The other limits are assumed too.
+**Rationale.** Two sources describe belts: a closed loop from stock lengths (SRC-16#p17) and an open belt clamped to the carriage (SRC-27#p13); both are kept. With 20-tooth pulleys, the 1,370 mm loop corresponds to 665 mm between centres. The 5% and the rounding to 50 mm are **assumed**: they reproduce the tutorial's 1,450 mm. The other limits are assumed too. The stock lengths are those that shops listed on 2026-12-30; a loop of 240 mm was not among them, so TC-3 brings its own list. The panel asks for one idler; the core takes several. The two screws of the clamp are left to the member. How tight a belt has to be is not worked out.
 
```
