---
id: R-WOOD-011
title: Test fit
status: active
version: pending
rev: 1
page: REQ.WOOD
slot: reqs
order: 11
source: [F-WOOD-8.C1, F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3]
constrained_by: [A-KERN-1, A-WOOD-1, A-UI-1]
design: [SCR-WOOD-04.E1, SCR-WOOD-04.E2, SCR-WOOD-04.S1, SCR-WOOD-04.S2, SCR-WOOD-04.I1, SCR-WOOD-04.I2, SCR-WOOD-03.S3, SCR-WOOD-03.I5]
requires: [R-WOOD-005, R-WOOD-006]
hash: 93f5cec1156c
pins: [specification@0.20.9]
refs: [A-UI-1, A-WOOD-1]
---

C1: A-WOOD-1 MUST report as a gap any distance above 0.010 in between faces that a joint brings together, beyond the joint's own fit gap, up to 2 in; faces further apart do not count as brought together.
C2: A-WOOD-1 MUST report as an overlap any two bodies that share a volume more than 0.001 in deep, reference and bought bodies included.
C3: A-WOOD-1 MUST give for each place its kind, the two parts and the size, sorted from largest to smallest, with sizes in the document's units.
C4: A-WOOD-1 MUST run after each change of a project that has joints, and on request, in the background; for 50 parts it MUST finish within 2 s.
C5: A-WOOD-1 MUST repair a gap or overlap in a joint on request by changing the length of the part that enters the joint, as one undoable step, and refuse when that part's length is set by a parameter, naming it, or when the part is a panel of a cabinet, whose sizes the cabinet sets.
C6: A-UI-1 MUST outline gaps in amber and overlaps in red with hatching, and zoom to a place when it is clicked; the outlines MUST disappear while the parts are apart.
C7: A-UI-1 MUST show "All joints fit" when nothing is found.
C8: A-UI-1 MUST tell, after a joint is made or changed, the largest place that it left open, with its repair, without the tool being open.
V1: Seeded gaps and overlaps are found with the right size, designed joints give no report, and a repair clears it.
