---
id: SCR-MODEL-13.CR-3
target: SCR-MODEL-13
kind: revision
version: 0.10.7
date: 2026-12-18
issue: "#30"
summary: "as built (#30): E1 and E7 quote only words the sweep panel shows as drawn (\"Circle (or click a region)\" in the Profile row, \"= 10 mm\" below the Circle field while it is typed in)"
pins: [definition@0.5.0]
from: 6a8f067f2772
to: 01c2b1109466
---

## Clauses

@ E1 edit
~ Profile | picked region | Revolve and Sweep show [-"1-]{+how+} [-region"-]{+many+} [-or-]{+regions+} [-"2-]{+are+} [-regions"-]{+picked (1 region, 2 regions)+} with a cross that picks nothing;{+ Sweep with none picked reads "Circle (or click a region)";+} Loft takes two or more, each a region of its own sketch, in a list in order (named by the sketch, [-with-]{+followed+} [-"·-]{+by ·+} region [-2"-]{+2+} when it has several).
@ E7 edit
~ Circle Ø | quick round profile without a sketch, 10 mm by default | Sweep only; shown while no region is [-picked,-]{+picked;+} [-when-]{+while+} [-Profile-]{+it+} [-reads-]{+is+} [-"Circle-]{+typed+} [-(or-]{+in,+} [-click-]{+the+} [-a-]{+value+} [-region)".-]{+shows below it ("= 10 mm").+}

## Files

(none)
