---
id: R-SKT-012
title: Splines and rounded sketch corners
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 12
source: [F-SKT-2.C1, F-SKT-2.C2]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-008, R-SKT-011]
design: [SCR-SKETCH-01.E1]
hash: 325ab035b7dd
pins: [specification@0.5.0]
---

C1: A-UI-1 MUST draw a spline through the clicked points and end it on a double-click or Enter.
C2: A-SOLV-1 MUST represent a spline as a curve with continuous curvature that passes through its points, and let each point take constraints and dimensions.
C3: A-SOLV-1 MUST keep a spline tangent to a line or arc at an end that has a tangent constraint.
C4: A-DOC-1 MUST let points be added to a spline and removed from it, down to two.
C5: A-DOC-1 MUST replace the corner where two lines or arcs meet with a tangent arc of the given radius, and dimension that radius.
C6: A-DOC-1 MUST keep the corner's original point as a construction point, so that dimensions to it still hold.
C7: A-UI-1 MUST show the largest radius that fits, and create nothing, when the given radius does not fit.
V1: A spline is sampled for its points and curvature, and a filleted corner for tangency and radius.
<!-- file: TC-1.md -->
---
id: TC-1
title: A spline goes through its points
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** the points (0,0), (20,15), (45,10), (70,30).

**When** a spline is made through them and sampled at 1000 places.

**Then** it passes within 1e-6 mm of each point, and the curvature on the two sides of each inner point differs by less than 1e-6 per mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Tangent at the end
verifies: [C3]
---

Framework: GoogleTest.

**Given** a horizontal line that ends at (0,0), and a spline that starts there with a tangent rule.

**When** the spline's second point is moved to (10, 25).

**Then** the spline's direction at (0,0) is (1,0) within 1e-6 rad.
<!-- file: TC-3.md -->
---
id: TC-3
title: Add and remove points
verifies: [C4]
---

Framework: GoogleTest.

**Given** the four-point spline.

**When** a point is added between the second and the third, and then points are removed until removal is refused.

**Then** the counts go 5, 4, 3, 2, and the next removal is refused.
<!-- file: TC-4.md -->
---
id: TC-4
title: Fillet keeps the corner
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** a 100 × 60 rectangle with a width dimension from corner to corner.

**When** one corner of that width gets a fillet of 8.

**Then** there is an arc of radius 8 tangent to both sides, with a radius dimension of 8, and the width is still 100 to the construction point.
<!-- file: TC-5.md -->
---
id: TC-5
title: Too large
verifies: [C7]
---

Framework: Qt Test.

**Given** a 40 × 20 rectangle with plain corners.

**When** a fillet of 25 is typed on one corner.

**Then** the field shows "Largest that fits: 20", and the corner is unchanged.
<!-- file: prose.md -->
**Requirement.** A spline is a smooth curve through the points that are clicked; a double-click or Enter ends it. It passes exactly through each point, has no sudden change in curvature, and can be made tangent to a line at its end. Its points can be dimensioned like any others, and points can be added or removed.

Fillet rounds one corner where two lines or arcs meet, with a typed radius that becomes a dimension. The original corner stays as a construction point, so a size measured to the corner keeps its meaning. If the radius is too big, the largest one that fits is shown and nothing is made.

**Rationale.** The spline is for trim lines and other organic curves (SRC-24 step 9). Keeping the corner point stops a fillet from silently changing the width of a part.

**Verification.** A spline is sampled for its points and curvature, and a filleted corner for tangency and radius.

- TC-1 (GoogleTest): A spline goes through its points.
- TC-2 (GoogleTest): Tangent at the end.
- TC-3 (GoogleTest): Add and remove points.
- TC-4 (GoogleTest): Fillet keeps the corner.
- TC-5 (Qt Test): Too large.
