---
id: R-ASM-011
title: Positioning constraints for parts
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 11
source: [F-ASM-4.AC1, F-ASM-4.AC2, F-ASM-4.AC5, F-ASM-4.C1, F-ASM-4.C3]
constrained_by: [A-ASM-1, A-SOLV-1]
design: [SCR-ASM-04.E1, SCR-ASM-04.E2, SCR-ASM-04.E3, SCR-ASM-04.E5, SCR-ASM-04.S1, SCR-ASM-04.S2]
requires: [R-ASM-001]
hash: affeb4a4b341
pins: [specification@0.21.4]
---

C1: A-ASM-1 MUST offer centre on, concentric, distance, align (horizontal or vertical), equal spacing, symmetric, angle and lock position, between parts, or between a part and a face, edge or opening.
C2: A-SOLV-1 MUST solve them with each part as a rigid body with two shifts and one turn on the chosen plane, within 0.001 mm and 0.001 degrees.
C3: A-ASM-1 MUST keep constraints when their target moves or changes size.
C4: A-ASM-1 MUST move the part with it.
C5: A-ASM-1 MUST refuse a constraint that contradicts others.
C6: A-ASM-1 MUST leave all parts in place when it refuses one.
C7: A-ASM-1 MUST show the sketches' conflict card with the constraints in words.
C8: A-ASM-1 MUST mark a constraint whose target no longer exists, keep the part where it is, and offer to pick again.
C9: A-ASM-1 MUST accept values, units and parameters for distance, equal spacing and angle.
C10: A-ASM-1 MUST solve 50 parts with 100 constraints within 16 ms on the minimum hardware.
V1: A display centred on its opening follows the opening.
<!-- file: TC-1.md -->
---
id: TC-1
title: Display and opening
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a case with a 70 x 40 mm opening centred at (60, 30), and a display.

**When** Centre on is applied, and the opening is moved to (65, 30) and widened to 74 mm.

**Then** the display's centre is at (60, 30), and then at (65, 30), within 0.001 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Equal spacing
verifies: [C1, C9]
---

**Runner.** GoogleTest (core)

**Given** four buttons in a row with one spacing value of =gap, gap = 12.

**When** gap is changed to 14.

**Then** the distances between neighbours are 12.000, and then 14.000 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Contradiction
verifies: [C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a D-pad 22 mm from the left edge.

**When** a distance of 30 mm from the same edge is added.

**Then** it is refused, the card names both distances, and no part has moved.
<!-- file: TC-4.md -->
---
id: TC-4
title: The opening is deleted
verifies: [C8]
---

**Runner.** GoogleTest (core)

**Given** the display of TC-1.

**When** the opening is deleted.

**Then** the constraint is marked with Pick again, and the display stays at (65, 30).
<!-- file: TC-5.md -->
---
id: TC-5
title: The other constraints
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** parts for concentric, align, symmetric, angle and lock position, each from a random start.

**When** each constraint is applied.

**Then** it holds within 0.001, and it removes 2, 1, 3, 1 and 3 free movements.
<!-- file: TC-6.md -->
---
id: TC-6
title: Budget
verifies: [C10]
---

**Runner.** GoogleTest (core)

**Given** 50 parts with 100 constraints on the CI reference machine.

**When** one is dragged for 2 s.

**Then** each solve takes 16 ms or less.
<!-- file: prose.md -->
**Requirement.** Whole parts take the constraints that sketches have. They are solved by the sketch solver, with each part as one rigid shape on a plane.

- The assembly solver must offer centre on, concentric, distance, align (horizontal or vertical), equal spacing, symmetric, angle and lock position, between parts, or between a part and a face, edge or opening.
- The sketch solver must solve them with each part as a rigid body with two shifts and one turn on the chosen plane, within 0.001 mm and 0.001 degrees.
- The assembly solver must keep constraints when their target moves or changes size, and must move the part with it.
- The assembly solver must refuse a constraint that contradicts others, must leave all parts in place when it refuses one, and must show the sketches' conflict card with the constraints in words.
- The assembly solver must mark a constraint whose target no longer exists, keep the part where it is, and offer to pick again.
- The assembly solver must accept values, units and parameters for distance, equal spacing and angle.
- The assembly solver must solve 50 parts with 100 constraints within 16 ms on the minimum hardware.

**Rationale.** One language for sketches and parts, solved by PlaneGCS (SRC-15#p46, SRC-28#p19). Automatic layout and Place from case build on this later. The 50 parts and 100 constraints are assumed; the 16 ms is the sketch budget in SRC-15#p57.

**Verification.** GoogleTest covers each constraint with its counts of free movement, contradictions and random drags. A display centred on its opening follows the opening.
