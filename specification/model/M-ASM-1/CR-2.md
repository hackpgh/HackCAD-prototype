---
id: M-ASM-1.CR-2
target: M-ASM-1
kind: correction
version: pending
date: 2026-12-28
issue: "#103"
summary: "as built (#103): own solver in space, a set of joints of which none can be left out, one still part per sub-assembly, suggestions for library parts only and as fixed joints, limits of the automatic joints, ends and values as the project keeps them"
from: a7e3cfa77bc5
to: dfd15039507d
---

## Clauses

@ F6 replace
- grounded: bool — fixed in space, the starting point of the assembly; comes with the joints
+ grounded: bool — the part of its sub-assembly that joints leave where it is; without one it is the first
@ F10 insert after F9
+ loose: bool — a member deleted its automatic joint, so it gets none again

## Files

(none)
