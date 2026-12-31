---
id: R-CAM-020
title: Simulation finds what could go wrong
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 20
source: [F-CAM-4.AC2, F-CAM-4.AC6, F-CAM-4.C2, F-CAM-4.C3]
constrained_by: [A-CAM-2, A-CAM-1]
design: [SCR-CAM-03.E4, SCR-CAM-03.E5, SCR-CAM-03.S3, SCR-CAM-03.S4, SCR-CAM-03.I2, SCR-CAM-03.I3, SCR-CAM-03.E6]
requires: [R-CAM-012, R-CAM-004]
hash: 9f607c5a24c2
pins: [specification@0.21.4]
---

C1: A-CAM-2 MUST report a gouge where the tool cuts more than 0.1 mm into the finished part.
C2: A-CAM-2 MUST report uncut stock where more than 0.1 mm is left in a place that an operation was to clear.
C3: A-CAM-2 MUST list the rounding that the chosen bit leaves in inside corners as a note, not as a finding.
C4: A-CAM-2 MUST report every rapid move during which any part of the tool or the holder touches stock that is still there at that moment.
C5: A-CAM-2 MUST report a tool that is too short when the cut is deeper than its cutting length, or when its shank or holder touches the stock or the part.
C6: A-CAM-2 MUST report contact, or a distance of less than 2 mm, between the moving tool or holder and the workholding.
C7: A-CAM-2 MUST report travel exceeded when the distance between the highest and lowest coordinate in X, Y or Z, counting the retracted moves and the zero point itself (where the bit is touched off), is greater than the machine's travel.
C8: A-CAM-2 MUST give each finding its kind, its setup, its operation, its move, its place and its size.
C9: A-CAM-2 MUST check every move with a cell size of 0.1 mm or less, whatever the playback speed is.
C10: A-CAM-2 MUST give the same findings with and without a GPU.
C11: A-CAM-2 MUST store with its result a fingerprint of every input (stock, part, workholding, zero, setups, operations, tools, feeds, toolpaths and machine profile).
C12: A-CAM-2 MUST report "not simulated" if the run was cancelled, failed or ran out of memory.
C13: A-UI-1 MUST move the scrubber, the view and the selected operation to a finding when it is clicked.
V1: A job made to contain each problem is caught, and its corrected twin is clean.
<!-- file: TC-1.md -->
---
id: TC-1
title: Gouge
verifies: [C1, C8]
---

**Runner.** GoogleTest (core)

**Given** a 6 mm deep pocket in a part, with the operation set to 7 mm.

**When** it is simulated.

**Then** one gouge of 1.0 mm within 0.1 is reported, with the operation and the place; at 6 mm there is none.
<!-- file: TC-2.md -->
---
id: TC-2
title: Uncut stock
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 50 x 50 mm pocket with 3.175 mm corners, whose path leaves out a 5 mm strip, and the same pocket cleared completely with a 12.7 mm bit.

**When** both are simulated.

**Then** the first reports the strip; the second reports no finding, and a note about the corners.
<!-- file: TC-3.md -->
---
id: TC-3
title: Rapid through stock
verifies: [C4]
---

**Runner.** GoogleTest (core)

**Given** a move at rapid from one pocket to the next at Z -2 mm with stock between them, and the same move at Z +5 mm.

**When** both are simulated.

**Then** the first is reported with its move number; the second is not.
<!-- file: TC-4.md -->
---
id: TC-4
title: Too short
verifies: [C5]
---

**Runner.** GoogleTest (core)

**Given** a 20 mm deep pocket with a tool of 15 mm cutting length, and one whose holder is 18 mm above the tip beside a 30 mm wall.

**When** both are simulated.

**Then** each is reported as "too short" with the missing length.
<!-- file: TC-5.md -->
---
id: TC-5
title: A clamp in the way
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** a clamp 1.5 mm from the outline's path, and then 5 mm away.

**When** both are simulated.

**Then** the first is reported with 1.5 mm; the second is clean.
<!-- file: TC-6.md -->
---
id: TC-6
title: Out of travel
verifies: [C7]
---

**Runner.** GoogleTest (core)

**Given** a machine with 838 mm of X travel and a job that spans 838.5 mm including its lead-in, and then one that needs 80 mm in Z on a 76 mm machine.

**When** both are simulated.

**Then** each is reported with its axis, the needed distance and the travel.
<!-- file: TC-7.md -->
---
id: TC-7
title: Same answer without a GPU
verifies: [C9, C10]
---

**Runner.** GoogleTest (core)

**Given** the jobs of TC-1 to TC-6.

**When** they are simulated with the GPU and without it, at 1x and at 50x.

**Then** the lists of findings are equal.
<!-- file: TC-8.md -->
---
id: TC-8
title: Only a complete run counts
verifies: [C11, C12]
---

**Runner.** GoogleTest (core)

**Given** a clean job.

**When** its simulation is cancelled at 90%, fails for lack of memory, and is then completed.

**Then** the state is "not simulated" twice and then "passed"; changing a single feed value makes the stored fingerprint differ.
<!-- file: TC-9.md -->
---
id: TC-9
title: From finding to move
verifies: [C13]
---

**Runner.** Qt Test (shell)

**Given** a job with the gouge of TC-1.

**When** its line is clicked.

**Then** the scrubber is at the move, the place is in view, hatched in red, and the pocket operation is selected.
<!-- file: prose.md -->
**Requirement.** The simulation runs every move of every setup against the real blank, the finished part, the bit with its holder, the workholding and the machine's travel. It reports six kinds of problem, and only a complete run with no findings counts as a pass.

- The simulation must report a gouge where the tool cuts more than 0.1 mm into the finished part.
- The simulation must report uncut stock where more than 0.1 mm is left in a place that an operation was to clear, and must list the rounding that the chosen bit leaves in inside corners as a note, not as a finding.
- The simulation must report every rapid move during which any part of the tool or the holder touches stock that is still there at that moment.
- The simulation must report a tool that is too short when the cut is deeper than its cutting length, or when its shank or holder touches the stock or the part.
- The simulation must report contact, or a distance of less than 2 mm, between the moving tool or holder and the workholding.
- The simulation must report travel exceeded when the distance between the highest and lowest coordinate in X, Y or Z, counting the retracted moves and the zero point itself (where the bit is touched off), is greater than the machine's travel.
- The simulation must give each finding its kind, its setup, its operation, its move, its place and its size.
- The simulation must check every move with a cell size of 0.1 mm or less, whatever the playback speed is, and must give the same findings with and without a GPU.
- The simulation must store with its result a fingerprint of every input (stock, part, workholding, zero, setups, operations, tools, feeds, toolpaths and machine profile), and must report "not simulated" if the run was cancelled, failed or ran out of memory.
- The app window must move the scrubber, the view and the selected operation to a finding when it is clicked.

**Rationale.** This check decides whether G-code may be written, so it runs in the core at a fixed precision and does not depend on what the screen can draw. A cancelled or partial run must never look like a pass. The six kinds are from SRC-15#p54; **assumed:** the 0.1 mm limits and the 2 mm distance from clamps. The travel check compares sizes only, because HackCAD does not know where zero lies on the machine.

**Verification.** GoogleTest keeps a pair of jobs for each kind, one wrong and one right, and runs them with the GPU switched off as well. Cancelled and failed runs are tested as "not simulated". A job made to contain each problem is caught, and its corrected twin is clean.
