---
id: R-CAM-038
title: Mill this board
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 38
source: [F-CAM-8.C5, F-CAM-8.AC2, F-CAM-8.AC4]
constrained_by: [A-CAM-1, A-ELEC-1, A-CAM-3]
design: [SCR-CAM-05.I1, SCR-CAM-05.E1, SCR-CAM-05.S2, SCR-CAM-05.S3]
requires: [R-CAM-036, R-CAM-026]
hash: ec21a4434406
---

C1: A-CAM-1 MUST make a complete job from a board with one action: the space's board-milling machine, copper-clad stock of the board's thickness with a margin of at least 12.35 mm if pins are needed, the zero, and the operations of the board sequence.
C2: A-CAM-1 MUST choose the machine that the space library marks for circuit boards (the Genmitsu at HackPGH).
C3: A-CAM-1 MUST ask when there is none or more than one.
C4: A-CAM-1 MUST make the affected operations again when traces, holes, the outline or the board's rules change, keeping the member's changes to bits, feeds, passes and tabs.
C5: A-CAM-1 MUST mark the simulation out of date after every change to the board's geometry.
C6: A-CAM-1 MUST keep a job for viewing after its board was deleted.
C7: A-CAM-1 MUST refuse to post such a job.
C8: A-CAM-3 MUST write the board's job as one file per side with the bit changes inside it for a profile in the mode "one file per setup".
C9: A-CAM-3 MUST refuse a board's job while its machine profile is not Ready.
V1: The handheld's double-sided board goes from one click to two clean setups.
<!-- file: TC-1.md -->
---
id: TC-1
title: From board to job
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** the night-light board, and a library that marks one machine for circuit boards; then a library with none.

**When** Mill this board is called.

**Then** the first gives the four operations on that machine; the second asks for a machine and makes no job.
<!-- file: TC-2.md -->
---
id: TC-2
title: Following the board
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the job of TC-1 with 4 passes set by hand and a clean simulation.

**When** a trace is moved by 1 mm, and a 1.0 mm hole is added.

**Then** isolation and the 1.0 mm drilling are made again with 31 holes, 4 passes are kept, 0.9 mm drilling is not recalculated, and the simulation is out of date.
<!-- file: TC-3.md -->
---
id: TC-3
title: Files per side
verifies: [C8, C9]
---

**Runner.** GoogleTest (core)

**Given** the double-sided board on a Ready test profile with a bitsetter, and on the shipped Genmitsu profile.

**When** both are simulated and posted.

**Then** the first gives two files, each with its bit changes inside; the second simulates and is refused with the missing values.
<!-- file: TC-4.md -->
---
id: TC-4
title: The board is deleted
verifies: [C6, C7]
---

**Runner.** Qt Test (shell)

**Given** a job made from a board.

**When** the board is deleted.

**Then** the job stays visible with "Choose another board", and posting is refused.
<!-- file: prose.md -->
**Requirement.** One action on a board designed in HackCAD makes the whole job and keeps it in step with the board.

- The toolpath engine must make a complete job from a board with one action: the space's board-milling machine, copper-clad stock of the board's thickness with a margin of at least 12.35 mm if pins are needed, the zero, and the operations of the board sequence.
- The toolpath engine must choose the machine that the space library marks for circuit boards (the Genmitsu at HackPGH), and must ask when there is none or more than one.
- The toolpath engine must make the affected operations again when traces, holes, the outline or the board's rules change, keeping the member's changes to bits, feeds, passes and tabs.
- The toolpath engine must mark the simulation out of date after every change to the board's geometry.
- The toolpath engine must keep a job for viewing after its board was deleted, and must refuse to post such a job.
- The G-code post must write the board's job as one file per side with the bit changes inside it for a profile in the mode "one file per setup", and must refuse a board's job while its machine profile is not Ready.

**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. SRC-31 replaces the file per bit of SRC-21#p14 for the Genmitsu. Until the Genmitsu's profile is complete, the job can be planned and simulated, but not posted.

**Verification.** GoogleTest with both boards and a test profile that is Ready; Qt Test for the link. The handheld's double-sided board goes from one click to two clean setups.
