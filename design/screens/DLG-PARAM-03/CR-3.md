---
id: DLG-PARAM-03.CR-3
target: DLG-PARAM-03
kind: correction
version: pending
date: 2026-12-23
issue: "#59"
summary: "as built (#59): the Gridfinity set is pasted through this dialog, which names the set and the count it adds"
pins: [definition@0.11.2]
from: 26f8d137f8dc
to: d415477ce3ac
---

## Clauses

@ E1 edit
~ Heading | "Add [-2-]{+4+} parameters from Gridfinity" | the set's name and count
@ I1 replace
- entry: Paste set in SCR-PARAM-01
+ entry: Paste set in SCR-PARAM-01, or Add the Gridfinity set… in its menu, which brings the built-in set

## Files

(none)
