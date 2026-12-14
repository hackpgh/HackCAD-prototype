---
id: R-FEAT-001
title: Extrude a profile and make its mesh
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 1
source: [F-FEAT-1.AC1]
constrained_by: [A-KERN-1, A-EVAL-1, A-API-1, ADR-2, ADR-3]
hash: d9b22165bf6a
---

C1: A-KERN-1 MUST extrude a closed planar profile, with any number of holes, by a distance greater than 0 along a direction that is not parallel to its plane, into one closed solid.
C2: A-KERN-1 MUST return an error value and no shape for an open profile, a profile that crosses itself, and a distance of 0.001 mm or less.
C3: A-KERN-1 MUST turn a solid into a triangle mesh whose distance from the true surface is at most a given chord tolerance and whose neighbouring facets differ by at most a given angle.
C4: A-KERN-1 MUST supply the edges of the solid as polylines with the same tolerance, and the face or edge that each triangle and polyline belongs to.
C5: A-KERN-1 MUST supply volume, surface area, bounding box and the number of faces, edges and corners of a shape.
C6: A-API-1 MUST supply meshes and edges without any kernel type in the interface.
V1: A box is extruded through the C interface on all three systems, and its measures are compared.
<!-- file: TC-1.md -->
---
id: TC-1
title: A box and a plate with a hole
verifies: [C1, C5]
---

GoogleTest.

**Given** an 80 × 40 mm rectangle, without and with a Ø10 circle in the middle.

**When** both are extruded by 10 mm.

**Then** the volumes are 32,000 mm³ and 31,214.602 mm³ (± 0.001), the bounding box is 80 × 40 × 10 mm, and the counts are 6 faces, 12 edges, 8 corners for the box and 7 faces for the plate.
<!-- file: TC-2.md -->
---
id: TC-2
title: Faulty outlines
verifies: [C2]
---

GoogleTest.

**Given** three sides of a rectangle; a figure-eight outline; a rectangle.

**When** they are extruded by 10, 10 and 0 mm.

**Then** the errors are open_profile, self_crossing and zero_distance, and no shape is returned.
<!-- file: TC-3.md -->
---
id: TC-3
title: Mesh within tolerance
verifies: [C3, C4]
---

GoogleTest.

**Given** a Ø20 × 10 mm cylinder, chord tolerance 0.05 mm, angle 15°.

**When** it is meshed.

**Then** no triangle's centre is more than 0.05 mm from the cylinder, at least 24 facets go round it, every triangle has a face number from 1 to 3, and the mesh is closed.
<!-- file: TC-4.md -->
---
id: TC-4
title: Through the C interface
verifies: [C6]
---

GoogleTest, C interface contract test on the three systems.

**Given** an empty document.

**When** a command makes the 80 × 40 × 10 mm extrude, and the mesh is fetched.

**Then** the mesh has 12 triangles and 12 edge lines, and the public header compiles in a C file without any kernel header.
<!-- file: prose.md -->
**Requirement.** The kernel adapter turns a flat closed outline, which may have holes, into a solid by moving it along a direction. An open outline, one that crosses itself, or a distance of 0.001 mm or less (assumed) gives an error instead of a shape. For the screen it makes a triangle mesh and edge lines that stay within a chosen distance and angle of the true surface, and it says for every triangle and line which face or edge it belongs to, so that hovering and clicking work. It also measures volume, area, bounding box and counts, which the tests rely on. No Open CASCADE type is visible outside the adapter.

**Rationale.** This is the first geometry in the project and proves the chain from core to screen (SRC-29#p2). Hiding the kernel behind the adapter allows it to be replaced later (SRC-17#p3).

**Verification.** A box, a plate with a hole and faulty outlines are tested on macOS, Linux and Windows.
