---
id: R-MOT-002
title: Drive a joint with a motor
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 2
source: [F-MOT-1.C2]
constrained_by: [A-MOT-1]
design: [SCR-MOTION-02.E4, SCR-MOTION-02.A1]
requires: [R-MOT-001]
hash: 8857d7782345
---

C1: A-MOT-1 MUST let a motor, or any revolute or slider joint, be driven at a constant speed, taking the speed from the motor part where it states one.
C2: A-MOT-1 MUST refuse a speed that is not a finite number.
C3: A-MOT-1 MUST treat a negative speed as the other direction.
C4: A-MOT-1 MUST let the driven joint be moved to a typed value or with a handle, moving everything that is linked to it.
C5: A-MOT-1 MUST refuse a second drive on joints that are already linked to a driven one, naming the first drive.
C6: A-MOT-1 MUST report the joint value at which the mechanism cannot move further.
V1: The toaster's motor joint runs at 60 rpm without a typed number.
<!-- file: TC-1.md -->
---
id: TC-1
title: N20 motor
verifies: [C1, C4]
---

**Runner.** GoogleTest (core)

**Given** a 60 rpm N20 motor on the crank of the 6, 30, 18, 28 mm linkage.

**When** Drive ▸ Motor joint is chosen, and the crank is set to 90 degrees.

**Then** the speed is 60 rpm, one turn takes 1 s, and the linkage closes at 90 degrees.
<!-- file: TC-2.md -->
---
id: TC-2
title: Refusals
verifies: [C2, C3, C5]
---

**Runner.** GoogleTest (core)

**Given** the 3 : 1 gear pair with a driven pinion.

**When** a speed of NaN, a speed of -60, and a drive on the large gear are set.

**Then** the first is refused, the second turns the other way, and the third is refused, naming the pinion's drive.
<!-- file: TC-3.md -->
---
id: TC-3
title: It jams
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** a linkage of 17, 30, 18 and 28 mm with a driven crank.

**When** it is driven through one turn.

**Then** the stop is reported with the crank's angle, and the parts stay at the last valid position.
<!-- file: prose.md -->
**Requirement.** A driven joint is the input of a mechanism. Its speed comes from the motor part, and it can be turned by hand.

- The motion engine must let a motor, or any revolute or slider joint, be driven at a constant speed, taking the speed from the motor part where it states one.
- The motion engine must refuse a speed that is not a finite number, and must treat a negative speed as the other direction.
- The motion engine must let the driven joint be moved to a typed value or with a handle, moving everything that is linked to it.
- The motion engine must refuse a second drive on joints that are already linked to a driven one, naming the first drive.
- The motion engine must report the joint value at which the mechanism cannot move further.

**Rationale.** The motor joint "makes the crank the input, so you can run the mechanism instead of dragging it" (SRC-24#p16).

**Verification.** GoogleTest with the toaster's linkage. The toaster's motor joint runs at 60 rpm without a typed number.
