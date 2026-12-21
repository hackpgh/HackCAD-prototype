---
id: F-FEAT-9.CR-1
target: F-FEAT-9
kind: clarification
version: pending
date: 2026-12-20
issue: "#292"
summary: "as built: shell, draft, split, fit, edge profile, conditions and final-result acceptance criteria made measurable (#292)"
from: e0c3e6da8116
to: 9f2b5d2e0c70
---

## Clauses

@ AC5 insert after AC4
+ A click on an edge picks it and the edges that run on smoothly from it; a second click takes them out again (UC-1).
@ AC6 insert after AC5
+ The profile is picked from the part's sketches, newest first; Upside down, Other side and Inset turn and move it (UC-1).
@ AC7 insert after AC6
+ A profile that is open, or too wide for a rounded corner, turns the preview red with the edge and the reason, and OK stays off (UC-1).
@ AC8 insert after AC7
+ Sharp corners are mitred and rounded corners are followed, so the swept body has no gap at any corner of the four-sided cell (UC-1).
@ AC9 insert after AC8
+ Edges of another body are read as that body was at the step, so a foot made from a cell does not move when the cell is cut later (UC-1).
@ AC10 insert after AC9
+ Edge profile is a tool of 3D print, after Fit (UC-1).

## Files

(none)
