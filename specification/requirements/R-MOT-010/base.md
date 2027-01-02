---
id: R-MOT-010
title: Test full travel and Press buttons
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 10
source: [F-MOT-2.AC1, F-MOT-2.AC5, F-MOT-2.C4, F-MOT-2.C7]
constrained_by: [A-MOT-1]
design: [SCR-MOTION-01.E1]
requires: [R-MOT-009]
hash: 8b14989c8ff6
---

C1: A-MOT-1 MUST run each free joint with limits from its lowest to its highest limit and back, one after another with the others at rest, and then all together.
C2: A-MOT-1 MUST run a revolute joint without limits through one full turn.
C3: A-MOT-1 MUST leave out a slider without limits and say so.
C4: A-MOT-1 MUST run joints tied by a link once, through their driver.
C5: A-MOT-1 MUST bring every joint back to where it was when the study ends or is stopped.
C6: A-MOT-1 MUST check each button cap that lies over a switch by moving it by the switch's travel, and report "reaches the switch", "does not reach" with the missing distance, or "binds" with the part that it hits.
V1: The slide runs from 0 to 500 and the pan from -45° to 45°, and then both together.
<!-- file: TC-1.md -->
---
id: TC-1
title: The slider
verifies: [C1, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a slide from 0 to 500 mm at 100 mm, driven by a belt, and a pan from -45 to 45 degrees at 10 degrees.

**When** Test full travel is run.

**Then** there are three parts, slide, pan and both, with every limit reached within 0.001; the motor is not run separately, and the joints end at 100 mm and 10 degrees.
<!-- file: TC-2.md -->
---
id: TC-2
title: No limits
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a free wheel and a slider without limits.

**When** the test is run.

**Then** the wheel makes one turn, and the slider is listed as "left out: no limits".
<!-- file: TC-3.md -->
---
id: TC-3
title: Three buttons
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** switches with 0.25 mm of travel, one cap that touches its switch, one 0.4 mm above it, and one that hits the case after 0.1 mm.

**When** Press buttons is run.

**Then** the results are "reaches", "does not reach, 0.15 mm short", and "binds on Front shell".
<!-- file: prose.md -->
**Requirement.** Two ready-made studies replace keyframes: one runs every joint to its limits, the other presses every button.

- The motion engine must run each free joint with limits from its lowest to its highest limit and back, one after another with the others at rest, and then all together.
- The motion engine must run a revolute joint without limits through one full turn, and must leave out a slider without limits and say so.
- The motion engine must run joints tied by a link once, through their driver.
- The motion engine must bring every joint back to where it was when the study ends or is stopped.
- The motion engine must check each button cap that lies over a switch by moving it by the switch's travel, and report "reaches the switch", "does not reach" with the missing distance, or "binds" with the part that it hits.

**Rationale.** Keyframes are unfamiliar to most members (UF-19). Interference at rest does not show a button that binds when it is pressed (UF-65). Caps move along the switch's own axis; its travel comes from the library part.

**Verification.** GoogleTest with the slider and a case with three buttons. The slide runs from 0 to 500 and the pan from -45° to 45°, and then both together.
