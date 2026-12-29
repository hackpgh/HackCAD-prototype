---
id: M-LIB-1.CR-6
target: M-LIB-1
kind: correction
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): the data of an electronic part for circuit boards"
from: 5eb9e7deb0e5
to: 920520a9804f
---

## Clauses

@ F10 replace
- electrical: map · optional — pins with their roles, and ratings
+ electronic: map · optional — of a part of a circuit: its designator's letters, pins with number, name and role, ratings, pads with their size, shape and hole, the outline and marks of its silkscreen, holes without copper, height above the board, ports (openings with a place, direction and size), the edge that a connector puts on the board's outline, and whether it runs warm; in mm, in the part's frame, seen from above. Not the footprint of F8, which cuts a host

## Files

(none)
