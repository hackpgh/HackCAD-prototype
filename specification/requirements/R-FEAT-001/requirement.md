---
id: R-FEAT-001
title: Extrude a profile and make its mesh
status: active
version: 0.3.3
rev: 1
page: REQ.FEAT
slot: reqs
order: 1
source: [F-FEAT-1.AC1]
constrained_by: [A-KERN-1, A-EVAL-1, A-API-1, ADR-2, ADR-3]
hash: c111319dad81
refs: [A-API-1, A-KERN-1]
pins: [specification@0.20.18]
---

C1: A-KERN-1 MUST extrude a closed planar profile, with any number of holes, by a distance greater than 0 along a direction that is not parallel to its plane, into one closed solid.
C2: A-KERN-1 MUST return an error value and no shape for an open profile, a profile that crosses itself, and a distance of 0.001 mm or less.
C3: A-KERN-1 MUST turn a solid into a triangle mesh; where every round face was extruded square to its profile, its distance from the true surface is at most a given chord tolerance and its neighbouring facets differ by at most a given angle.
C4: A-KERN-1 MUST supply the edges of the solid as polylines with the same tolerance, and the face or edge that each triangle and polyline belongs to.
C5: A-KERN-1 MUST supply volume, surface area, bounding box and the number of faces, edges and corners of a shape; the line where a round face closes on itself counts as an edge.
C6: A-API-1 MUST supply meshes and edges without any kernel type in the interface.
C7: A-KERN-1 SHOULD keep the same chord tolerance and angle on round faces that lean or are cut by another solid.
C8: A-KERN-1 MUST return an error value and no shape for a hole outside the outline or inside another hole, a direction parallel to the plane, and a number it cannot use: not finite, beyond 1 km, or a piece of outline shorter than 0.00001 mm.
V1: A box is extruded through the C interface on all three systems, and its measures are compared.
