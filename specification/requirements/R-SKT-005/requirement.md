---
id: R-SKT-005
title: A sketch attaches to a plane or to any flat face
status: active
version: 0.8.11
rev: 1
page: REQ.SKT
slot: reqs
order: 5
source: [F-SKT-1.C1, F-SKT-1.C2, F-SKT-1.AC1, F-SKT-1.AC3]
constrained_by: [A-DOC-1, A-KERN-1, A-NAME-1]
design: [SCR-SKETCH-01.I1]
hash: a2899abcaf31
pins: [specification@0.10.27]
refs: [A-DOC-1, A-KERN-1, A-NAME-1]
---

C1: A-DOC-1 MUST create a sketch attached to an origin plane, a datum plane, or a planar face of any body in the project, including bodies of inserted library parts.
C2: A-NAME-1 MUST store the attachment to a face as a persistent reference, not as coordinates.
C3: A-KERN-1 MUST place the sketch origin of a face attachment at the face's centroid.
C4: A-KERN-1 MUST set the sketch's normal to the face's outward normal, and its X axis along the face's longest straight edge.
C5: A-KERN-1 MUST, for a face with no straight edge, set the X axis to the project's X axis projected onto the face, or the project's Y axis when X is normal to the face.
C6: A-KERN-1 MUST point the X axis so that its largest project component is positive.
C7: A-DOC-1 MUST place a sketch on a body of another part in the active part, and leave the other part unchanged.
C8: A-DOC-1 MUST refuse to attach a sketch to a face that has no persistent name, say why, and leave the project unchanged.
C9: A-KERN-1 MUST give a sketch on the Top, Front and Right planes the normals +Z, -Y and +X, and the X axes +X, +X and +Y.
V1: For each fixture face, the reported origin, normal and X axis match the values worked out by hand.
