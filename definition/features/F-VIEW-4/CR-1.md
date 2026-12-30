---
id: F-VIEW-4.CR-1
target: F-VIEW-4
kind: clarification
version: 0.12.4
date: 2026-12-30
issue: "#402"
summary: "#402 audit: what counts as faded, how it is reported and how a click behaves made measurable as built"
from: 0c975e398a64
to: 41e4e482589d
---

## Clauses

@ AC4 insert after AC3
+ While parts are faded the status block reads "Parts in front are see-through: N" with their number and names (UC-1).
@ AC5 insert after AC4
+ A click on a faded part selects the selected part when that lies behind it, and otherwise the faded part (UC-1).
@ AC6 insert after AC5
+ The faded parts follow a turn of the view or a moving part within 100 ms and do not flicker (UC-1).

## Files

(none)
