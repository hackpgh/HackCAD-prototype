---
id: R-SKT-005
title: A sketch attaches to a plane or to any flat face
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 5
source: [F-SKT-1.C1, F-SKT-1.C2, F-SKT-1.AC1, F-SKT-1.AC3]
constrained_by: [A-DOC-1, A-KERN-1, A-NAME-1]
design: [SCR-SKETCH-01.I1]
hash: dcc65cf95bc7
pins: [specification@0.5.0]
---

C1: A-DOC-1 MUST create a sketch attached to an origin plane, a datum plane, or a planar face of any body in the project, including bodies of inserted library parts.
C2: A-NAME-1 MUST store the attachment to a face as a persistent reference, not as coordinates.
C3: A-KERN-1 MUST place the sketch origin of a face attachment at the face's centroid.
C4: A-KERN-1 MUST set the sketch's normal to the face's outward normal, and its X axis along the face's longest straight edge.
C5: A-KERN-1 MUST, for a face with no straight edge, set the X axis to the project's X axis projected onto the face, or the project's Y axis when X is normal to the face.
C6: A-KERN-1 MUST point the X axis so that its largest project component is positive.
C7: A-DOC-1 MUST place a sketch on a body of another part in the active part, and leave the other part unchanged.
V1: For each fixture face, the reported origin, normal and X axis match the values worked out by hand.
<!-- file: TC-1.md -->
---
id: TC-1
title: Origin and axes on a box face
verifies: [C1, C3, C4, C6]
---

Framework: GoogleTest.

**Given** a box from (0,0,0) to (508, 355.6, 19) mm.

**When** a sketch is attached to its top face.

**Then** the origin is (254, 177.8, 19), the normal (0,0,1) and the X axis (1,0,0).
<!-- file: TC-2.md -->
---
id: TC-2
title: A round face
verifies: [C5]
---

Framework: GoogleTest.

**Given** a Ø22 cylinder of height 10 with its axis along Z.

**When** a sketch is attached to its top face.

**Then** the origin is the circle's centre and the X axis is (1,0,0).
<!-- file: TC-3.md -->
---
id: TC-3
title: A sketch on another part's face
verifies: [C1, C7]
---

Framework: GoogleTest.

**Given** a part "End plate", active and empty, and a part "Rail" with one extruded body.

**When** a sketch is attached to the rail's end face.

**Then** the sketch is listed in End plate, its plane lies on the rail's end face, and Rail's feature list is unchanged.
<!-- file: TC-4.md -->
---
id: TC-4
title: The attachment is a reference
verifies: [C2]
---

Framework: GoogleTest.

**Given** a sketch attached to a box's top face.

**When** the document is saved and its `document.json` is read.

**Then** the sketch's attachment holds the feature ID and generator path of the face, and no plane coordinates.
<!-- file: TC-5.md -->
---
id: TC-5
title: Datum and origin planes
verifies: [C1]
---

Framework: GoogleTest.

**Given** an empty part and a datum plane 25 mm above the Top plane.

**When** one sketch is attached to the Right plane and one to the datum plane.

**Then** their normals are (1,0,0) and (0,0,1), and the second lies at z = 25.
<!-- file: prose.md -->
**Requirement.** A sketch can be attached to the Top, Front or Right plane, to a datum plane, or to a flat face of any body in the project. That includes bodies of other parts and of library parts such as a rail or a motor. The sketch belongs to the part being worked on; the other part is not changed.

On a face, the sketch's origin is the face's centroid and its normal points out of the body. The X axis runs along the face's longest straight edge, in the positive direction. A face with no straight edge, such as the end of a cylinder, uses the project's X axis, or its Y axis when X is square to the face. The direction and round-face rules are assumed; SRC-15 states only "normal, X along the longest straight edge".

The attachment is stored as a reference to the face, not as a position.

**Rationale.** A predictable origin and direction mean that the same face always gives the same sketch axes, so typed positions stay meaningful after a rebuild.

**Verification.** For each fixture face, the reported origin, normal and X axis match the values worked out by hand.

- TC-1 (GoogleTest): Origin and axes on a box face.
- TC-2 (GoogleTest): A round face.
- TC-3 (GoogleTest): A sketch on another part's face.
- TC-4 (GoogleTest): The attachment is a reference.
- TC-5 (GoogleTest): Datum and origin planes.
