---
id: R-MOT-006
title: Belt drive with real lengths
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 6
source: [F-MOT-1.AC3, F-MOT-1.C5]
constrained_by: [A-MOT-1, A-LIB-1, A-ASM-1]
design: [DLG-MOTION-02.E1, DLG-MOTION-02.E2, DLG-MOTION-02.E3, DLG-MOTION-02.E4, DLG-MOTION-02.E5, DLG-MOTION-02.E6, DLG-MOTION-02.S1, DLG-MOTION-02.S2, DLG-MOTION-02.S3]
requires: [R-MOT-001]
hash: d97248c85e23
pins: [specification@0.21.4]
---

C1: A-MOT-1 MUST work out the loop length from the pulleys' pitch diameters (teeth x pitch / pi) and positions as straight parts plus arcs, within 0.1 mm, for two or more pulleys.
C2: A-MOT-1 MUST, for an open belt, add 5% for clamping and round up to the next 50 mm for the length to buy.
C3: A-MOT-1 MUST, for a closed loop, choose the nearest stock length from the library and say how far, and which way, to move the idler.
C4: A-MOT-1 MUST refuse a closed loop that needs a longer move than the idler's slot allows.
C5: A-MOT-1 MUST add a belt clamp to the driven part, and the link from the motor to its slider, in the same undoable step.
C6: A-MOT-1 MUST report pulleys that are not in one plane within 0.5 mm or not parallel within 0.5 degrees, with the offset.
C7: A-MOT-1 MUST report parts that the belt passes through.
C8: A-MOT-1 MUST warn when fewer than 6 teeth of a driven pulley are in contact.
C9: A-MOT-1 MUST work out everything again when the pulleys move or their teeth change.
C10: A-ASM-1 MUST list the belt on the BOM with the length to buy.
V1: The camera slider gives 40 mm per turn, a 1,370 mm loop, 1,450 mm to buy and 80 steps per mm.
<!-- file: TC-1.md -->
---
id: TC-1
title: The camera slider
verifies: [C1, C2, C5, C10]
---

**Runner.** GoogleTest (core)

**Given** 20-tooth GT2 pulleys with centres 665 mm apart, and a carriage on a slider.

**When** Belt drive is made on them.

**Then** the loop is 1370.0 mm within 0.1, the length to buy is 1450 mm and is on the BOM, there is a clamp on the carriage, and one motor turn moves it by 40 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Different pulleys
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** 20 and 40 teeth, 100 mm apart.

**When** the length is worked out.

**Then** it is 260.41 mm within 0.1.
<!-- file: TC-3.md -->
---
id: TC-3
title: Closed loop
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** 20-tooth pulleys 98 mm apart, stock lengths of 200, 240 and 280 mm, and an idler slot of ±5 mm; and then pulleys 110 mm apart.

**When** a closed loop is chosen.

**Then** the first takes 240 mm and says to move the idler 2.0 mm away; the second is refused, because 10 mm is more than the slot allows.
<!-- file: TC-4.md -->
---
id: TC-4
title: Out of line and blocked
verifies: [C6, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** an idler 3 mm higher than the pulley, and a post in the belt's path.

**When** each is made.

**Then** the first reports 3 mm with Line up pulleys, and the second names the post.
<!-- file: TC-5.md -->
---
id: TC-5
title: Longer travel
verifies: [C9]
---

**Runner.** GoogleTest (core)

**Given** the slider with travel = 500 and an idler that follows travel.

**When** travel is changed to 700.

**Then** the loop is 1770.0 mm, and the length to buy is 1900 mm.
<!-- file: prose.md -->
**Requirement.** Three clicks, on the pulley, the idler and the carriage, give a belt of the right length, its clamp, its link and the numbers for the firmware.

- The motion engine must work out the loop length from the pulleys' pitch diameters (teeth x pitch / pi) and positions as straight parts plus arcs, within 0.1 mm, for two or more pulleys.
- The motion engine must, for an open belt, add 5% for clamping and round up to the next 50 mm for the length to buy.
- The motion engine must, for a closed loop, choose the nearest stock length from the library and say how far, and which way, to move the idler, and must refuse a closed loop that needs a longer move than the idler's slot allows.
- The motion engine must add a belt clamp to the driven part, and the link from the motor to its slider, in the same undoable step.
- The motion engine must report pulleys that are not in one plane within 0.5 mm or not parallel within 0.5 degrees, with the offset.
- The motion engine must report parts that the belt passes through, and must warn when fewer than 6 teeth of a driven pulley are in contact.
- The motion engine must work out everything again when the pulleys move or their teeth change.
- The assembly solver must list the belt on the BOM with the length to buy.

**Rationale.** Two sources describe belts: a closed loop from stock lengths (SRC-16#p17) and an open belt clamped to the carriage (SRC-27#p13); both are kept. With 20-tooth pulleys, the 1,370 mm loop corresponds to 665 mm between centres. The 5% and the rounding to 50 mm are **assumed**: they reproduce the tutorial's 1,450 mm. The other limits are assumed too.

**Verification.** GoogleTest compares with the exact formula. The camera slider gives 40 mm per turn, a 1,370 mm loop, 1,450 mm to buy and 80 steps per mm.
