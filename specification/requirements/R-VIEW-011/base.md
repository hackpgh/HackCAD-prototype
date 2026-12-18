---
id: R-VIEW-011
title: Exact measurements between picked geometry
status: active
version: 0.3.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 11
source: [F-VIEW-7.AC1, F-VIEW-7.AC2, F-VIEW-7.AC3, F-VIEW-7.AC4, F-VIEW-7.C1, F-VIEW-7.C2, F-VIEW-7.C3, SRC-18#p28]
constrained_by: [A-KERN-1, A-API-1]
hash: 73bd7040eaff
pins: [specification@0.12.6]
---

C1: A-KERN-1 MUST return for two picked vertices, edges, faces or sketch curves the smallest distance between them, the nearest point on each, and the difference along X, Y and Z, calculated on the exact geometry and not on the display mesh.
C2: A-KERN-1 MUST return for one pick: the length of an edge; the radius and diameter of a circular or arc edge, and of a cylindrical or spherical face; the area of a flat face; and the position of a vertex.
C3: A-KERN-1 MUST return the distance between the centres or axes when both picks are circular edges, or cylindrical faces with parallel axes, in addition to the smallest distance.
C4: A-KERN-1 MUST return the angle between two straight edges, two flat faces, or a straight edge and a flat face, as the angle from 0° to 90°, together with its supplement.
C5: A-KERN-1 MUST treat two directions within 0.001° of each other as parallel, and then return the distance and no angle.
C6: A-KERN-1 MUST measure bodies at their placed position, so that picks in different instances are measured where they stand.
C7: A-KERN-1 MUST return distance 0 for picks that touch, and say whether their bodies only touch or share volume.
C8: A-API-1 MUST offer the measurement as a query that adds nothing to the command log and leaves the document unchanged.
C9: A-KERN-1 MUST be exact to 0.0001 mm and 0.001° for bodies up to 2000 mm.
C10: A-KERN-1 MUST return an error that names the pick when its geometry no longer exists, and no value.
V1: Known solids give the values worked out by hand, within C9.
<!-- file: TC-1.md -->
---
id: TC-1
title: Distances in a box
verifies: [C1, C5, C9]
---

GoogleTest, core.

**Given** a box 40 × 20 × 10 mm with one corner at the origin.
**When** two opposite corners are measured, then the top and bottom faces, then one corner and the opposite 40 mm edge of the far side.
**Then** the first gives 45.8258 mm with 40, 20 and 10 along X, Y and Z; the second gives 10 mm and no angle; the third gives 22.3607 mm; each within 0.0001 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Round things
verifies: [C2, C3]
---

GoogleTest, core.

**Given** a plate 60 × 30 × 5 mm with two through holes of 8 mm diameter, 30 mm apart.
**When** the edge of one hole is measured, then its inner face, then the edges of both holes on the top face.
**Then** the first two give diameter 8 mm and radius 4 mm, and the edge also gives length 25.1327 mm; the last gives a smallest distance of 22 mm and a centre distance of 30 mm. A display mesh made with a coarse chord of 0.5 mm changes none of them.
<!-- file: TC-3.md -->
---
id: TC-3
title: Angles
verifies: [C2, C4, C5]
---

GoogleTest, core.

**Given** a 40 × 20 × 10 mm box with one 40 mm edge chamfered 2 mm at 45°, and a second solid whose top is tilted by 0.0005°.
**When** the chamfer and the top face are measured, then two adjacent sides, then the tilted top and its base, and then the 40 × 20 mm base alone.
**Then** the angles are 45° with 135°, and 90° with 90°; the third gives a distance and no angle; the fourth gives an area of 800 mm².
<!-- file: TC-4.md -->
---
id: TC-4
title: Between placed parts
verifies: [C6, C7]
---

GoogleTest, core.

**Given** two instances of a 10 mm cube, the second moved 10.2 mm along X, then 10 mm, then 9 mm.
**When** the two facing sides are measured each time, and then the nearest faces of the two bodies at 9 mm.
**Then** the gap is 0.2 mm; then 0 and "touching"; then the facing sides give 1 mm and the result says that the bodies share volume.
<!-- file: TC-5.md -->
---
id: TC-5
title: Asking changes nothing
verifies: [C8, C10]
---

GoogleTest, core, through the C interface.

**Given** a saved project with a filleted box.
**When** 100 measurements are asked, then the fillet is deleted and its former edge is measured.
**Then** after the 100 the command log has the same length and the document is still unmodified; the last query returns an error naming the missing edge, with no value.
<!-- file: prose.md -->
**Requirement.** The core answers one question: what is the size of this, or the distance and angle between these two? It uses the exact shape, never the triangles on screen, so a hole's diameter is its true diameter.

- **One pick** gives an edge's length, a round edge's or face's radius and diameter, a flat face's area, or a corner's position.
- **Two picks** give the smallest distance, the two nearest points, and the difference along X, Y and Z.
- **Two round things** also give the distance between their centres or axes.
- **Two straight or flat things** that are not parallel also give their angle, from 0° to 90°, and its other side (45° and 135°). Parallel things give only a distance.
- **Parts in an assembly** are measured where they stand.
- **Touching** things give 0, and the answer says whether the bodies only touch or overlap.

Values are exact to 0.0001 mm and 0.001° for bodies up to 2000 mm. A pick that no longer exists gives an error, not a number. Asking changes nothing in the project.

**Rationale.** Members trust the number and cut to it. Measuring the display mesh would report a round hole as slightly too small. The angle between two faces has two valid readings, so both are returned. The accuracy, the parallel limit and the area of a face are assumed; the reference guide names only distance, angle and radius (SRC-18#p28).

**Verification.** GoogleTest on solids whose sizes are known.
