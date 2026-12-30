---
id: R-MOT-001
title: Links between joints
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 1
source: [F-MOT-1.C1, F-MOT-1.AC6, F-MOT-1.C8]
constrained_by: [A-MOT-1, A-ASM-1]
design: [SCR-MOTION-02.E1, SCR-MOTION-02.E2, SCR-MOTION-02.E3, SCR-MOTION-02.E5, SCR-MOTION-02.S2, SCR-MOTION-02.S3]
requires: [R-ASM-005]
hash: 39c279279539
pins: [specification@0.21.4]
---

C1: A-MOT-1 MUST offer these links: gear pair (revolute to revolute), belt (revolute to slider, or revolute to revolute), lead screw (revolute to slider or cylindrical) and rack and pinion (revolute to slider).
C2: A-MOT-1 MUST keep the linked movements at their ratio within 0.001 mm or 0.001 degrees in both directions, whichever side is moved.
C3: A-MOT-1 MUST take the ratio from the parts: teeth for gears, teeth x pitch for belts, pitch x starts for screws, and pi x module x teeth for racks.
C4: A-MOT-1 MUST stop all linked movements when any of them reaches its limit.
C5: A-MOT-1 MUST refuse a link that would drive a joint that another link already drives, or that would close a loop with a different ratio, naming the other link.
C6: A-MOT-1 MUST let several screws be driven together as one movement.
C7: A-MOT-1 MUST let a link's direction be reversed.
C8: A-MOT-1 MUST work out steps per mm and steps per degree from the motor's steps per turn (200 by default), the microstepping (1/16 by default) and the ratio, shown to 2 decimals.
C9: A-MOT-1 MUST keep a link whose joint has been deleted, marked as incomplete, without moving anything by it.
V1: Turning either screw moves the gantry 8 mm per turn and stops at the slider's limit.
<!-- file: TC-1.md -->
---
id: TC-1
title: Four links
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** gears of 20 and 60 teeth, a belt with a 20-tooth pulley of 2 mm pitch, a screw of 8 mm pitch, and a rack of module 1 with a pinion of 20 teeth.

**When** each driver is turned by one turn, and then each driven side is moved back.

**Then** the movements are 120 degrees, 40 mm, 8 mm and 62.832 mm, and the drivers return to 0.
<!-- file: TC-2.md -->
---
id: TC-2
title: Two lead screws
verifies: [C4, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a gantry on a slider from 0 to 400 mm with two 8 mm screws driven together.

**When** the motor is turned by 60 turns.

**Then** the gantry stops at 400 mm, and both screws stop at 50 turns.
<!-- file: TC-3.md -->
---
id: TC-3
title: Firmware numbers
verifies: [C8]
---

**Runner.** GoogleTest (core)

**Given** the screw, the belt and the 3 : 1 pan gears, with 200 steps and 1/16.

**When** the steps are requested.

**Then** they are 400.00 and 80.00 steps per mm and 26.67 steps per degree.
<!-- file: TC-4.md -->
---
id: TC-4
title: Refused and incomplete
verifies: [C5, C9]
---

**Runner.** GoogleTest (core)

**Given** a slider driven by a belt.

**When** a lead screw is linked to the same slider, and then the motor's joint is deleted.

**Then** the first is refused, naming the belt; the belt is then marked as incomplete, and the slider moves freely.
<!-- file: prose.md -->
**Requirement.** A link ties the movement of one joint to another by a fixed ratio: turns to turns, or turns to travel.

- The motion engine must offer these links: gear pair (revolute to revolute), belt (revolute to slider, or revolute to revolute), lead screw (revolute to slider or cylindrical) and rack and pinion (revolute to slider).
- The motion engine must keep the linked movements at their ratio within 0.001 mm or 0.001 degrees in both directions, whichever side is moved.
- The motion engine must take the ratio from the parts: teeth for gears, teeth x pitch for belts, pitch x starts for screws, and pi x module x teeth for racks.
- The motion engine must stop all linked movements when any of them reaches its limit.
- The motion engine must refuse a link that would drive a joint that another link already drives, or that would close a loop with a different ratio, naming the other link.
- The motion engine must let several screws be driven together as one movement, and must let a link's direction be reversed.
- The motion engine must work out steps per mm and steps per degree from the motor's steps per turn (200 by default), the microstepping (1/16 by default) and the ratio, shown to 2 decimals.
- The motion engine must keep a link whose joint has been deleted, marked as incomplete, without moving anything by it.

**Rationale.** The four links are from SRC-15#p17 and SRC-18#p27. The numbers for firmware must come from the same ratio that moves the model. The motor defaults match the tutorials' values of 80, 26.67 and 400.

**Verification.** GoogleTest with values worked out by hand. Turning either screw moves the gantry 8 mm per turn and stops at the slider's limit.
