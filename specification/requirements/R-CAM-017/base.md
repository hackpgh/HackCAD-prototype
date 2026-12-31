---
id: R-CAM-017
title: Flipped setup on registration pins
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 17
source: [F-CAM-1.AC4, F-CAM-1.AC5, F-CAM-1.C4]
constrained_by: [A-CAM-1]
design: [DLG-CAM-02.E1, DLG-CAM-02.E3, DLG-CAM-02.E4, DLG-CAM-02.E6, DLG-CAM-02.S1, DLG-CAM-02.S2]
requires: [R-CAM-009, R-CAM-003]
hash: 570fae296285
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST turn the blank by 180 degrees about the stock's centre line parallel to X or to Y, so that a flip on X takes (x, y, z) to (x, -y, -z) measured from the stock's centre.
C2: A-CAM-1 MUST place two pins on the flip axis, one in each margin, with a default diameter of 6.35 mm, and with at least 3 mm of material between a hole and both the stock's edge and the part.
C3: A-CAM-1 MUST refuse to place pins when the margin is narrower than the pin's diameter plus 6 mm, giving the margin that is needed.
C4: A-CAM-1 MUST make drilling the pin holes the first operation of the first setup, through the stock and 6 mm into the spoilboard.
C5: A-CAM-1 MUST work out where each pin hole lies after the flip and report an error naming the pin and the distance when it misses its hole by more than 0.05 mm.
C6: A-CAM-1 MUST treat a failed pin check as a reason that blocks posting.
C7: A-CAM-1 MUST move the outline cut to the last setup and cut it last there.
V1: The router table's pins are at (0.25, 7.5) and (20.75, 7.5) in, and land on themselves after the flip.
<!-- file: TC-1.md -->
---
id: TC-1
title: The router table
verifies: [C1, C2, C4, C7]
---

**Runner.** GoogleTest (core)

**Given** a 21 x 15 in blank with a 1/2 in margin.

**When** a setup flipped on X is added.

**Then** the pins are at (0.25, 7.5) and (20.75, 7.5) in, setup A starts with the pin holes 25.05 mm deep, setup B ends with the outline, and the recess centre at (x, y) in A lies at (x, 15 - y) in B.
<!-- file: TC-2.md -->
---
id: TC-2
title: A pin off the axis
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the same job.

**When** pin 1 is moved to y = 7.0 in.

**Then** the check reports pin 1 landing 1.0 in from its hole, and posting is refused for that reason.
<!-- file: TC-3.md -->
---
id: TC-3
title: No room
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a blank with a 10 mm margin.

**When** a flip is added with 6.35 mm pins.

**Then** it is refused, and a margin of at least 12.35 mm is asked for.
<!-- file: TC-4.md -->
---
id: TC-4
title: Flip on Y
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** a 100 x 60 x 20 mm blank with a top pocket centred at (30, 20).

**When** a setup flipped on Y is added.

**Then** the same point lies at (70, 20) in the second setup.
<!-- file: prose.md -->
**Requirement.** Two pins in the margin put the blank back in the same place after it is turned over. The pins must lie on the flip axis, because only points on that line stay where they are.

- The toolpath engine must turn the blank by 180 degrees about the stock's centre line parallel to X or to Y, so that a flip on X takes (x, y, z) to (x, -y, -z) measured from the stock's centre.
- The toolpath engine must place two pins on the flip axis, one in each margin, with a default diameter of 6.35 mm, and with at least 3 mm of material between a hole and both the stock's edge and the part.
- The toolpath engine must refuse to place pins when the margin is narrower than the pin's diameter plus 6 mm, giving the margin that is needed.
- The toolpath engine must make drilling the pin holes the first operation of the first setup, through the stock and 6 mm into the spoilboard.
- The toolpath engine must work out where each pin hole lies after the flip and report an error naming the pin and the distance when it misses its hole by more than 0.05 mm.
- The toolpath engine must treat a failed pin check as a reason that blocks posting.
- The toolpath engine must move the outline cut to the last setup and cut it last there.

**Rationale.** The flip axis and the pins are easy to get wrong (UF-27, SRC-20#p26), and an error ruins the second side. The 3 mm wall, the 6 mm depth in the spoilboard and the 0.05 mm tolerance are assumed.

**Verification.** GoogleTest works through the router table's numbers and moves a pin off the axis. The router table's pins are at (0.25, 7.5) and (20.75, 7.5) in, and land on themselves after the flip.
