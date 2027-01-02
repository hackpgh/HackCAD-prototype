---
id: A-KERN-1.CR-5
target: A-KERN-1
kind: revision
version: pending
date: 2027-01-01
issue: "#98"
summary: "As built (#98): reliefs from depth pictures and models as one smooth body, with its limits, its own PNG and TIFF readers, JPEG through the shell, and the note that a relief is not milled yet"
from: f8b08298ff08
to: a809ee40941c
---

## Clauses

@ P1 replace
- provides: solids — make, extrude, revolve, sweep, loft, boolean, fillet, chamfer, shell, draft, split, thread
+ provides: solids — make, extrude, revolve, sweep, loft, boolean, fillet, chamfer, shell, draft, split, thread, and a carving: a smooth surface over a grid of at most 400 × 400 heights, closed to a body, flat or round a cylinder or a cone
@ P2 edit
~ provides: measure — [-volume,-]{+volume+} [-area,-]{+and area (of a body with a surface of more than 100 spans by the kernel's plain method, as its adaptive one takes most of a minute),+} bounding box, centre of mass, distance, interference volume, face and edge counts

## Files

(none)
