---
id: M-SKT-1.CR-5
target: M-SKT-1
kind: correction
version: 0.20.4
date: 2026-12-21
issue: "#300"
summary: "as built (#300): the origin dialog is a small window that closes on a click elsewhere, a formula is worked out once, the letter O stands at the lower right of the mark, Dimension takes the mark as a point, and rules keep the origin of their making in from"
from: 0bb732ea4994
to: d0a0f7140776
---

## Clauses

@ F4 edit
~ constraints: list<Constraint> — id, type, entity references, value, driving or reference (`driving: false`, only measures), hidden mark, and where it applies: `locked` (the position that Lock position holds), `position` (the ID of the first rule of one Lock position action, which a member sees as one rule), `turned` (which of the four angles between two [-lines) and-]{+lines),+} `label` (where the label of a dimension stands, in mm from what it [-measures);-]{+measures) and `from` (of a distance from the origin and of a lock: the origin at the time of making, in the sketch's axes and mm; absent for the plane's 0,0);+} the formula of a value stays in the formulas of the feature, by the ID of the rule; a corner group is stored as in I4

## Files

(none)
