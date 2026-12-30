---
id: M-DOC-1.CR-9
target: M-DOC-1
kind: clarification
version: 0.21.4
date: 2026-12-30
issue: 402
summary: "audit (#402): plan set and face marks, which projects store"
from: 0d649990da8e
to: 1ea17ce3e83a
---

## Clauses

@ F21 insert after F20
+ planSet: map · optional — the paper of the printed plans, the order of their sheets and those left out, once a member changed them
@ F22 insert after F21
+ faceMarks: list<map> · optional — per face, by persistent name, its finish as Ra in micrometres when it is marked as machined and its datum letter when it is a datum

## Files

(none)
