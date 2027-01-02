---
id: R-MOT-008
title: Motion study with plot and scrubber
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 8
source: [F-MOT-2.AC2, F-MOT-2.AC3, F-MOT-2.C1, F-MOT-2.C2, F-MOT-2.C3, F-MOT-2.C6]
constrained_by: [A-MOT-1, A-ASM-1, A-REND-1]
design: [SCR-MOTION-01.E1, SCR-MOTION-01.E2, SCR-MOTION-01.E3, SCR-MOTION-01.E4, SCR-MOTION-01.E7, SCR-MOTION-01.E8, SCR-MOTION-01.S1, SCR-MOTION-01.S4, SCR-MOTION-01.S5, SCR-MOTION-01.A1, SCR-MOTION-01.A2, UXR-MOTION-002.C1, UXR-MOTION-002.C2]
requires: [R-MOT-002]
hash: fed3bf91f979
pins: [specification@0.21.4]
---

C1: A-MOT-1 MUST run One turn of motor as one full turn of the driven joint at its speed, solved at steps of at most 2 degrees and at most 0.1 s.
C2: A-MOT-1 MUST plot any joint's value with its lowest, highest and range, in degrees or in the project's length unit.
C3: A-UI-1 MUST move the model to the scrubber's moment within 33 ms, and the plot's cursor with it, in both directions.
C4: A-MOT-1 MUST store studies with the project.
C5: A-MOT-1 MUST mark a result out of date when a parameter, a joint or a part that it depends on changes.
C6: A-MOT-1 MUST run the study again on request.
C7: A-MOT-1 MUST show the earlier curve in a dashed line beside the new one.
C8: A-MOT-1 MUST stop at the last valid position and report the joint value when the mechanism cannot go on.
C9: A-MOT-1 MUST NOT draw a curve past that position.
C10: A-MOT-1 MUST let free joints be dragged outside a study with all linked parts following.
C11: A-UI-1 MUST tell several curves apart by line style and a label as well as colour.
C12: A-UI-1 MUST play in steps when the system asks for reduced motion.
V1: The flap reads 43 degrees with an 18 mm rocker and 51 degrees with 15 mm.
<!-- file: TC-1.md -->
---
id: TC-1
title: Rocker angle
verifies: [C1, C2]
---

**Runner.** GoogleTest (core)

**Given** the linkage 6, 30, 18, 28 mm with its crank driven at 60 rpm.

**When** One turn of motor is run, and the rocker is plotted.

**Then** the range is 42.6 degrees within 0.1, shown as 43°, over 1 s with at least 180 steps.
<!-- file: TC-2.md -->
---
id: TC-2
title: Tune it
verifies: [C4, C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** the study of TC-1.

**When** rocker_l is changed to 15 mm, and the study is run again.

**Then** it is marked out of date first, then the range is 51.0 degrees within 0.1, and the earlier curve is dashed.
<!-- file: TC-3.md -->
---
id: TC-3
title: Scrubber
verifies: [C3, C11, C12]
---

**Runner.** Qt Test (shell)

**Given** the study of TC-2 with two curves, and reduced motion on.

**When** the scrubber is moved to 0.25 s, and Play is pressed.

**Then** the crank is at 90 degrees, the cursor is at 0.25 s, playback goes in steps, and the two curves differ in line style and label.
<!-- file: TC-4.md -->
---
id: TC-4
title: It stops
verifies: [C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a crank of 17 mm with 30, 18 and 28 mm.

**When** One turn of motor is run.

**Then** the study ends at the last valid angle, which is reported, and the curve ends there.
<!-- file: TC-5.md -->
---
id: TC-5
title: Drag by hand
verifies: [C10]
---

**Runner.** GoogleTest (core)

**Given** the pan gears with a free pinion.

**When** the pinion is dragged by 90 degrees.

**Then** the table turns by 30 degrees.
<!-- file: prose.md -->
**Requirement.** A study moves the mechanism through one cycle, or through chosen values over time, and plots any joint. The plot and the model always show the same moment.

- The motion engine must run One turn of motor as one full turn of the driven joint at its speed, solved at steps of at most 2 degrees and at most 0.1 s.
- The motion engine must plot any joint's value with its lowest, highest and range, in degrees or in the project's length unit.
- The app window must move the model to the scrubber's moment within 33 ms, and the plot's cursor with it, in both directions.
- The motion engine must store studies with the project, and must mark a result out of date when a parameter, a joint or a part that it depends on changes.
- The motion engine must run the study again on request, and must show the earlier curve in a dashed line beside the new one.
- The motion engine must stop at the last valid position and report the joint value when the mechanism cannot go on, and must not draw a curve past that position.
- The motion engine must let free joints be dragged outside a study with all linked parts following.
- The app window must tell several curves apart by line style and a label as well as colour, and must play in steps when the system asks for reduced motion.

**Rationale.** The values are the toaster's (SRC-24#p18) and follow from the geometry: 42.6 and 51.0 degrees. The steps in time match the collision check of SRC-27#p22. The 2 degrees and 33 ms are assumed.

**Verification.** GoogleTest compares with the exact geometry; Qt Test for the scrubber. The flap reads 43 degrees with an 18 mm rocker and 51 degrees with 15 mm.
