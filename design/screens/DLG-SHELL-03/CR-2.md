---
id: DLG-SHELL-03.CR-2
target: DLG-SHELL-03
kind: correction
version: 0.4.4
date: 2026-12-14
issue: 7
summary: "as built (#7): page Files says when the space folder cannot be reached and which project type files are faulty"
pins: [definition@0.3.0]
from: 108ca8928e7b
to: 4f8ecff6e6ea
---

## Clauses

@ S3 insert after S2
+ state space folder unreachable, on page "Files": → amber "Can't reach ‹folder›. Using the built-in project types"
@ S4 insert after S3
+ state faulty project type file, on page "Files": → amber "‹file› is not used. ‹reason›", one line for each file

## Files

(none)
