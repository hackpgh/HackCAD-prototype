---
id: R-WOOD-011
title: Test fit
status: active
version: 0.21.3
rev: 2
page: REQ.WOOD
slot: reqs
order: 11
source: [F-WOOD-8.C1, F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3]
constrained_by: [A-KERN-1, A-WOOD-1, A-UI-1]
design: [SCR-WOOD-04.E1, SCR-WOOD-04.E2, SCR-WOOD-04.S1, SCR-WOOD-04.S2, SCR-WOOD-04.I1, SCR-WOOD-04.I2, SCR-WOOD-03.S3, SCR-WOOD-03.I5]
requires: [R-WOOD-005, R-WOOD-006]
hash: 641c716907b1
pins: [specification@0.21.4]
refs: [A-UI-1, A-WOOD-1]
---

C1: A-WOOD-1 MUST report as a gap any distance above 0.010 in between faces that a joint brings together, beyond the joint's own fit gap; for a joint that cannot be made it MUST take the distance between the faces where they are at most 2 in apart and otherwise the shortest distance between the two parts, which it does not offer to repair.
C2: A-WOOD-1 MUST report as an overlap any two bodies that share a volume more than 0.001 in deep, reference and bought bodies included, except the screws of a joint in the parts that it joins and a part in the hole that its footprint cuts.
C3: A-WOOD-1 MUST give for each place its kind, the two parts and the size, sorted from largest to smallest, with sizes in the document's units.
C4: A-WOOD-1 MUST run after each change of a project that has joints, in the background, and for 50 parts finish within 2 s; in a project without a joint it MUST run no test, overlapping parts included, and A-UI-1 says to join two parts.
C5: A-WOOD-1 MUST repair a gap or overlap in a joint on request by changing the length of the part that enters the joint, as one undoable step, and refuse with the reason when that length is set by a parameter, naming it, when the part is a panel or drawer part of a cabinet, when it is bought or a reference, when no length closes the joint, and for a place that only moving or another size mends.
C6: A-UI-1 MUST outline gaps in amber and overlaps in red with hatching, and zoom to a place when it is clicked; the outlines MUST disappear while the parts are apart.
C7: A-UI-1 MUST show "All joints fit" when nothing is found.
C8: A-UI-1 MUST tell, after a change that brings a gap or overlap that was not there before, the largest new one with its repair and outline all new ones, without the tool being open; what a project has when it is opened is not told.
V1: Seeded gaps and overlaps are found with the right size, designed joints give no report, and a repair clears it.
