---
id: M-PRT-1.CR-1
target: M-PRT-1
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Printer profile and packed plates as stored (#354)
from: 04ebdb41f94c
to: a363e1707bfd
---

## Clauses

@ F6 edit
~ clearances: map — {+press, +}slip, [-running-]{+run, hinge+} and [-press-]{+clear+} [-values-]{+gaps+} [-used-]{+in+} [-by-]{+mm,+} [-fits,-]{+each+} [-editable-]{+with+} [-per-]{+its+} [-printer-]{+origin (default, edited or test fit) and date+}
@ F8 edit
~ slicer: enum{+ · optional+} — prusaslicer or bambustudio, which sets how 3MF slots are written
@ F9 replace
- plates: list<Plate> · optional — in the project: bodies with quantity, orientation and position
+ packing: Packing · optional — kept in the project with its print settings: the plates, each with material, colour, edge distance and placed bodies, the bodies left off, and a fingerprint of what was packed
@ F10 insert after F9
+ sources: map — where each value of the profile comes from
@ F11 insert after F10
+ owner: enum — built-in, space or the member's own

## Files

(none)
