---
id: R-ASM-008
title: Exploded view and build order
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 8
source: [F-ASM-3.C1]
constrained_by: [A-ASM-1, A-REND-1]
design: [SCR-ASM-02.E1, SCR-ASM-02.E2, SCR-ASM-02.I2]
requires: [R-ASM-004]
hash: 15ce7489cbaa
pins: [specification@0.20.9]
---

C1: A-ASM-1 MUST move each part along its joint's axis or face direction, in the reverse order of joining, so that at 100% no two parts' boxes overlap.
C2: A-ASM-1 MUST list the build order as numbered steps that follow the slider.
C3: A-ASM-1 MUST let the member reorder them.
C4: A-ASM-1 MUST NOT change any position, joint or study.
C5: A-ASM-1 MUST return every part exactly to its place at 0%.
C6: A-UI-1 MUST let Space switch between assembled and exploded while the Explode panel is open, and only then.
C7: A-ASM-1 MUST keep a sub-assembly together as one step unless it is opened.
V1: The handheld can be read from the exploded view as a sequence of steps.
<!-- file: TC-1.md -->
---
id: TC-1
title: Apart and back
verifies: [C1, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the handheld's nine bodies.

**When** the slider is moved to 100% and back to 0.

**Then** at 100% no two boxes overlap, and at 0 all positions are exactly as before, with the document unchanged.
<!-- file: TC-2.md -->
---
id: TC-2
title: Order
verifies: [C2, C3, C7]
---

**Runner.** GoogleTest (core)

**Given** a cabinet joined in the order sides, back, and a drawer sub-assembly.

**When** the build order is read.

**Then** it lists sides, back and drawer as three steps, and opening the drawer adds its parts.
<!-- file: TC-3.md -->
---
id: TC-3
title: Space
verifies: [C6]
---

**Runner.** Qt Test (shell)

**Given** the Explode panel open, and then closed.

**When** Space is pressed in each state.

**Then** the first switches the view, and the second repeats the last tool.
<!-- file: prose.md -->
**Requirement.** A slider spreads the parts along the directions in which they are joined. It is a view only: no part or joint changes.

- The assembly solver must move each part along its joint's axis or face direction, in the reverse order of joining, so that at 100% no two parts' boxes overlap.
- The assembly solver must list the build order as numbered steps that follow the slider, and must let the member reorder them.
- The assembly solver must not change any position, joint or study, and must return every part exactly to its place at 0%.
- The app window must let Space switch between assembled and exploded while the Explode panel is open, and only then.
- The assembly solver must keep a sub-assembly together as one step unless it is opened.

**Rationale.** The view shows the order in which the real parts go together (SRC-19#p22). Two sources use Space differently (SRC-18#p28 for Explode, SRC-16#p34 for repeating the last tool); it toggles Explode only while that panel is open.

**Verification.** GoogleTest checks positions; Qt Test checks the key. The handheld can be read from the exploded view as a sequence of steps.
