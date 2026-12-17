---
id: UC-MODEL-04.CR-1
target: UC-MODEL-04
kind: correction
version: 0.8.12
date: 2026-12-16
issue: "#178"
summary: "as built (#178): the drag never waits for the pointer since #27"
pins: [definition@0.4.5]
from: 614760c9ebbc
to: 15e018344236
---

## Clauses

@ X3 replace
- S2 — the part is slow to rebuild → the solid waits until the member lets go, and the hint bar says so.
+ S2 — the part is slow to rebuild → the sketch still follows the pointer; the solid is rebuilt in the background and only the newest result is shown; when one rebuild takes longer than 1 s it is rebuilt when the pointer is let go and the hint bar says so (not built yet).

## Files

(none)
