---
id: SCR-MODEL-15.CR-3
target: SCR-MODEL-15
kind: clarification
version: 0.16.15
date: 2026-12-22
issue: "#320"
summary: "design audit 10 (#320): one Undo per feature, clearance from the printer profile"
pins: [definition@0.11.2]
from: 4c342b0b1990
to: 36d42e7a92b3
---

## Clauses

@ I3 insert after I2
+ Add on each of the three makes one Undo step; the clearance is filled in from the printer profile, and the row names the profile it came from; a hinge strip thinner than the nozzle width is refused (S2).

## Files

(none)
