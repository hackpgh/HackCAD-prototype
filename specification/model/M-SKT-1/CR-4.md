---
id: M-SKT-1.CR-4
target: M-SKT-1
kind: revision
version: 0.20.0
date: 2026-12-20
issue: "#300"
summary: "origin field F12: a sketch's local origin (#300, SRC-43)"
from: 8d24a6c4ca6c
to: 0bb732ea4994
---

## Clauses

@ meta.realizes
- [F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-7, F-SKT-10, F-SKT-11]
+ [F-SKT-12, F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-7, F-SKT-10, F-SKT-11]
@ F12 insert after F11
+ origin: Point2 · optional — the sketch's local origin, in its own axes and millimetres; present only when the member set one, and none means the 0,0 of the plane; it moves no entity and changes no constraint, and a rule made to the origin counts from the origin at the time of making

## Files

(none)
