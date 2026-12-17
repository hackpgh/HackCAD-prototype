---
id: M-FEAT-1.CR-1
target: M-FEAT-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 34023e995cf8
to: 055033730135
---

## Clauses

@ F4 replace
- inputs: list<PersistentRef> — faces, edges, regions or bodies it uses; each is a generator path plus a tag
+ inputs: list<PersistentRef> — faces, edges, regions or bodies it uses; each is a generator path plus a tag, and the fingerprint `seen` of what the part looked like (geometry type, centre, direction, size, neighbour names, the diagonal of the bounding box and how many parts had the name), with which a lost or likely reference is told from a found one

## Files

(none)
