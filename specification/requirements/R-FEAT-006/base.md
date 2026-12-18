---
id: R-FEAT-006
title: Sweep a profile along a path, also on a curved face
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 6
requires: [R-FEAT-002]
source: [F-FEAT-1.AC6, F-FEAT-1.AC8]
constrained_by: [A-KERN-1, A-EVAL-1, A-UI-1]
design: [SCR-MODEL-13.E4, SCR-MODEL-13.E5, SCR-MODEL-13.E6, SCR-MODEL-13.E7, SCR-MODEL-13.S3]
hash: fcc677d3ef93
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST sweep a closed profile along a path of connected lines, arcs, splines or edges, open or closed.
C2: A-EVAL-1 MUST turn the profile with the path by default, and keep its direction in space when Keep upright is chosen.
C3: A-EVAL-1 MUST fill corners of the path that are not smooth with a mitre.
C4: A-EVAL-1 MUST, with Follow face, project the path onto the picked face and the faces that join it smoothly, and keep the profile's centre on the surface and its axis along the surface normal.
C5: A-EVAL-1 MUST sweep a round profile from a diameter alone, without a profile sketch.
C6: A-EVAL-1 MUST return an error with the place when the path bends more tightly than the profile allows, or leaves the face with Follow face.
C7: A-EVAL-1 MUST support the four operations with the rules of R-FEAT-002.
V1: The volume of a swept tube and the distance of the toaster's bead from its surface are measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: A tube
verifies: [C1, C2, C5]
---

GoogleTest.

**Given** a path of a 50 mm line and a smooth quarter arc of 10 mm radius.

**When** Ø2 is swept along it as a new body.

**Then** the volume is 206.428 mm³ (± 0.02) and the end face is at right angles to the path.
<!-- file: TC-2.md -->
---
id: TC-2
title: Upright and mitred
verifies: [C2, C3]
---

GoogleTest.

**Given** a 4 × 2 mm rectangle and an L-shaped path of two 30 mm lines in the horizontal plane, and a path that climbs at 45°.

**When** both are swept, the second with Keep upright.

**Then** the L has one mitred corner, is closed, and has a volume of 480 mm³ (± 0.5); on the climbing path every section keeps its vertical direction.
<!-- file: TC-3.md -->
---
id: TC-3
title: The toaster's bead
verifies: [C4, C7]
---

GoogleTest.

**Given** the 90 × 60 × 70 mm body with 8 mm vertical corners, and a spline on the front face that runs round the right-hand corner.

**When** Ø2 is swept with Follow face and Join.

**Then** at 50 points along the path the centre of the section lies within 0.02 mm of the body's original surface; the result is one closed solid.
<!-- file: TC-4.md -->
---
id: TC-4
title: Too tight
verifies: [C6]
---

GoogleTest.

**Given** Ø10 on a path with an arc of 3 mm radius; a path that leaves the picked face without a smooth neighbour.

**When** both are swept.

**Then** the codes are path_too_tight and path_leaves_face, each with the position.
<!-- file: prose.md -->
**Requirement.** A closed profile is pushed along a path of connected lines, arcs, splines or edges. It turns with the path or, with Keep upright, keeps its direction. Sharp corners of the path are mitred. With Follow face the path is laid onto a curved face and the faces that join it smoothly, and the profile stays on the surface all the way round, as for the trim on the toaster. A round profile needs only a diameter. If the path bends too tightly for the profile, or leaves the face, the place is shown and nothing is built. New body, Join, Cut and Intersect work as for Extrude.

**Rationale.** A flat sketch cannot run round a corner, which is why the tutorial needs Follow face (SRC-24#p10, SRC-18#p33).

**Verification.** A tube by formula, the bead by distance measurements.
