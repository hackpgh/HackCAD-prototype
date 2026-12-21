---
id: UC-EXPORT-05.CR-1
target: UC-EXPORT-05
kind: correction
version: 0.16.5
date: 2026-12-21
issue: "#53"
summary: "as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads"
pins: [definition@0.11.0]
from: b40f40e3c93b
to: 29e2444e305a
---

## Clauses

@ meta.screens
- [DLG-EXPORT-04]
+ [DLG-EXPORT-04, DLG-EXPORT-05]
@ X3 insert after X2
+ S3 — a reference stands in the wrong place → the member moves it with DLG-EXPORT-05

## Files

(none)
