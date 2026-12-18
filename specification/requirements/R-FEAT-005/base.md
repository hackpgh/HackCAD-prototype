---
id: R-FEAT-005
title: Revolve a profile
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 5
requires: [R-FEAT-002]
source: [F-FEAT-1.AC5, F-FEAT-1.AC8]
constrained_by: [A-KERN-1, A-EVAL-1, A-UI-1]
design: [SCR-MODEL-13.E1, SCR-MODEL-13.E2, SCR-MODEL-13.E3, SCR-MODEL-13.E9, SCR-MODEL-13.S1, SCR-MODEL-13.S2]
hash: a0e0c1cf061d
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST revolve one or more closed regions around a sketch line, a straight edge or an axis by more than 0° and up to 360°.
C2: A-EVAL-1 MUST accept a profile that touches the axis along a line or in a point, and make a solid without a hole there.
C3: A-EVAL-1 MUST return an error when the profile crosses the axis or the axis is not in the plane of the profile.
C4: A-EVAL-1 MUST support the four operations with the rules of R-FEAT-002.
C5: A-UI-1 MUST ask for the profile and then for the axis, take the sketch's only construction line as the axis by itself, and preset 360°.
V1: A cylinder, a ring and a turned leg are compared with hand calculations.
<!-- file: TC-1.md -->
---
id: TC-1
title: Cylinder, ring and part turn
verifies: [C1, C2]
---

GoogleTest.

**Given** a 10 × 20 mm rectangle with one long side on the axis; a Ø4 circle whose centre is 10 mm from the axis.

**When** both are revolved by 360°, and the rectangle by 90°.

**Then** the volumes are 6,283.185, 789.568 and 1,570.796 mm³ (± 0.01); the cylinder has 3 faces and the ring 1.
<!-- file: TC-2.md -->
---
id: TC-2
title: Leg with a square top
verifies: [C4]
---

GoogleTest.

**Given** a 40 × 40 × 400 mm blank and a half profile that is 30 mm wide for the top 100 mm and 15 mm below.

**When** it is revolved with Intersect.

**Then** the section 50 mm below the top is a 40 × 40 mm square, and 200 mm below a Ø30 circle; the result is one closed solid.
<!-- file: TC-3.md -->
---
id: TC-3
title: Refused
verifies: [C3]
---

GoogleTest.

**Given** a rectangle that lies on both sides of the axis; an axis at right angles to the sketch plane.

**When** both are revolved.

**Then** the codes are profile_crosses_axis and axis_not_in_plane.
<!-- file: TC-4.md -->
---
id: TC-4
title: Picking
verifies: [C5]
---

Qt Test.

**Given** a sketch with a profile and one construction line, and another with two.

**When** R is pressed and the profile clicked in each.

**Then** in the first a ghost of 360° appears at once; in the second the hint bar says "Now click the axis".
<!-- file: prose.md -->
**Requirement.** A closed profile is turned around a line by up to 360°. The line can be a sketch line, a straight edge or an axis, and must lie in the plane of the profile. The profile may touch it, which gives a solid middle, but not cross it. New body, Join, Cut and Intersect work as for Extrude; Intersect with a square blank leaves a turned leg square where the profile is wider than the blank. If the sketch has exactly one construction line, it is taken as the axis.

**Rationale.** Legs, knobs and bushings need it (SRC-18#p23). The guided version for legs, with stations, is F-WOOD-5 and builds on this step.

**Verification.** Volumes by hand calculation.
