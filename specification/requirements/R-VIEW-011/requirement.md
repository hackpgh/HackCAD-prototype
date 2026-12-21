---
id: R-VIEW-011
title: Exact measurements between picked geometry
status: active
version: 0.14.2
rev: 1
page: REQ.VIEW
slot: reqs
order: 11
source: [F-VIEW-7.AC1, F-VIEW-7.AC2, F-VIEW-7.AC3, F-VIEW-7.AC4, F-VIEW-7.C1, F-VIEW-7.C2, F-VIEW-7.C3, SRC-18#p28]
constrained_by: [A-KERN-1, A-API-1]
hash: 6da1c9486984
pins: [specification@0.19.16]
refs: [A-API-1, A-KERN-1]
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
