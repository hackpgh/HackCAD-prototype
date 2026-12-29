---
id: R-ASM-004
title: Joint types and solving
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 4
source: [F-ASM-2.C1, F-ASM-2.AC1, F-ASM-2.AC4]
constrained_by: [A-ASM-1]
design: [DLG-ASM-01.E1, DLG-ASM-01.E2, DLG-ASM-01.E3, DLG-ASM-01.E6, DLG-ASM-01.S1, DLG-ASM-01.S2, DLG-ASM-01.S3, DLG-ASM-01.I2, SCR-ASM-01.E3]
requires: [R-ASM-001]
hash: 1899b39b9b81
---

C1: A-ASM-1 MUST offer these joints with these free movements: fixed, none; slider, along one line; revolute, around one axis; cylindrical, along and around one axis; planar, two directions in a plane and a turn in it; ball, all turns about a point.
C2: A-ASM-1 MUST satisfy every joint within 0.001 mm and 0.001 degrees.
C3: A-ASM-1 MUST find, for chains and closed loops, the solution nearest to the current position.
C4: A-ASM-1 MUST NOT jump to a mirrored solution.
C5: A-ASM-1 MUST, when no solution exists, leave all parts where they are and name the smallest set of joints that contradict each other.
C6: A-ASM-1 MUST report joints that repeat what others already fix as "not needed".
C7: A-ASM-1 MUST NOT treat them as an error when they agree.
C8: A-ASM-1 MUST refuse picks that cannot form the joint.
C9: A-ASM-1 MUST say which geometry it needs.
C10: A-ASM-1 MUST keep one part of the assembly still: the first one inserted, unless the member chooses another.
V1: Each joint allows exactly its own movements and no others.
<!-- file: TC-1.md -->
---
id: TC-1
title: Free movements
verifies: [C1, C2]
---

**Runner.** GoogleTest (core)

**Given** a cube joined to a still block by each of the six joints in turn.

**When** its free movements are counted, and it is pushed in every direction.

**Then** the counts are 0, 1, 1, 2, 3 and 3, and blocked directions move less than 0.001 mm or 0.001 degrees.
<!-- file: TC-2.md -->
---
id: TC-2
title: A closed loop
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a four-bar linkage of 6, 30, 18 and 28 mm with four revolute joints.

**When** the crank is turned through 360 degrees in steps of 5 degrees, forwards and back.

**Then** the loop closes at each step within 0.001 mm, the rocker never swaps sides, and it ends where it started.
<!-- file: TC-3.md -->
---
id: TC-3
title: Contradiction and repetition
verifies: [C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a carriage on a slider.

**When** a fixed joint that holds it 10 mm away from the line is added, and then a second slider along the same line.

**Then** the first is refused, naming both joints, and nothing moves; the second is accepted as "not needed".
<!-- file: TC-4.md -->
---
id: TC-4
title: Wrong picks
verifies: [C8, C9, C10]
---

**Runner.** Qt Test (shell)

**Given** the Joint panel with Slider chosen.

**When** two points are picked on spheres.

**Then** the panel asks for a straight edge or a flat face, no joint is added, and the first inserted part is still in place.
<!-- file: prose.md -->
**Requirement.** Six joints say how one part may move against another. The solver finds positions that satisfy all joints, or says which ones contradict each other and moves nothing.

- The assembly solver must offer these joints with these free movements: fixed, none; slider, along one line; revolute, around one axis; cylindrical, along and around one axis; planar, two directions in a plane and a turn in it; ball, all turns about a point.
- The assembly solver must satisfy every joint within 0.001 mm and 0.001 degrees.
- The assembly solver must find, for chains and closed loops, the solution nearest to the current position, and must not jump to a mirrored solution.
- The assembly solver must, when no solution exists, leave all parts where they are and name the smallest set of joints that contradict each other.
- The assembly solver must report joints that repeat what others already fix as "not needed", and must not treat them as an error when they agree.
- The assembly solver must refuse picks that cannot form the joint, and must say which geometry it needs.
- The assembly solver must keep one part of the assembly still: the first one inserted, unless the member chooses another.

**Rationale.** The joints and their descriptions are from SRC-18#p27. Fixed is the name that members see; SRC-15#p17 calls it fastened. A silent jump to a mirrored solution is the most confusing failure of such solvers. The tolerances are assumed.

**Verification.** GoogleTest counts the free movements of each joint, solves closed loops, and tries random drags. Each joint allows exactly its own movements and no others.
