---
id: R-MOT-007
title: Snap a motor to a rail end
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 7
source: [F-MOT-1.C6, F-MOT-1.AC3]
constrained_by: [A-MOT-1, A-LIB-1]
design: [SCR-MOTION-02.E8]
requires: [R-ASM-006]
hash: 63ca2cbd363a
pins: [specification@0.21.4]
---

C1: A-MOT-1 MUST offer the snap when a motor is dragged within 20 px of the end of an extrusion or rail.
C2: A-MOT-1 MUST offer Belt side Front and Back, and place the shaft upright beside the rail's end on that side.
C3: A-MOT-1 MUST set the first offset so that the motor and its pulley are at least 2 mm clear of the rail and of any wheels on it.
C4: A-MOT-1 MUST show both offsets as dimensions that can be dragged or typed.
C5: A-MOT-1 MUST add the chosen pulley to the shaft, at a height where its belt is level with the idler if one exists.
C6: A-MOT-1 MUST keep the motor at its offset from the rail's end when the rail's length changes.
V1: With Belt side Back, the slider's motor stands at X -32, Y 64 relative to the rail's end.
<!-- file: TC-1.md -->
---
id: TC-1
title: The slide motor
verifies: [C1, C2, C3, C4, C5]
---

**Runner.** Qt Test (shell)

**Given** the 600 mm 2040 rail along X from 0, and a NEMA 17 with Add pulley GT2 20T on.

**When** it is dropped at the left end, Back is chosen, and the offsets are set to 32 and 64 mm.

**Then** the shaft is upright at (-32, 64) with the pulley on it, and choosing Front mirrors it to (-32, -64).
<!-- file: TC-2.md -->
---
id: TC-2
title: Clear by default
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** the rail with V-wheels 25 mm out from its centre.

**When** the motor is snapped without changing the offsets.

**Then** no point of the motor or pulley is nearer than 2 mm to the rail or the wheels.
<!-- file: TC-3.md -->
---
id: TC-3
title: A longer rail
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** the motor at the left end, and a second one at the right end.

**When** rail_len is changed from 600 to 800 mm.

**Then** the first stays at -32, and the second moves by 200 mm.
<!-- file: prose.md -->
**Requirement.** Instead of typing coordinates, the member drops the motor near the end of a rail and chooses the side on which the belt runs.

- The motion engine must offer the snap when a motor is dragged within 20 px of the end of an extrusion or rail.
- The motion engine must offer Belt side Front and Back, and place the shaft upright beside the rail's end on that side.
- The motion engine must set the first offset so that the motor and its pulley are at least 2 mm clear of the rail and of any wheels on it, and must show both offsets as dimensions that can be dragged or typed.
- The motion engine must add the chosen pulley to the shaft, at a height where its belt is level with the idler if one exists.
- The motion engine must keep the motor at its offset from the rail's end when the rail's length changes.

**Rationale.** Members cannot know X -32 and Y 64 before the plate exists (UF-14, SRC-27#p26). The 2 mm and the 20 px are assumed.

**Verification.** GoogleTest for positions; Qt Test for the drag. With Belt side Back, the slider's motor stands at X -32, Y 64 relative to the rail's end.
