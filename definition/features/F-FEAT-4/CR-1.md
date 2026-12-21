---
id: F-FEAT-4.CR-1
target: F-FEAT-4
kind: clarification
version: pending
date: 2026-12-20
issue: "#292"
summary: "as built: shell, draft, split, fit, edge profile, conditions and final-result acceptance criteria made measurable (#292)"
from: 280e7ba3c9c7
to: 5ff4f79ebb7f
---

## Clauses

@ AC7 insert after AC6
+ Shell with two layers, a wall of 2 mm, a gap of 1.5 mm and 12 ribs builds; a 13th rib is not accepted (UC-1).
@ AC8 insert after AC7
+ In the Shell panel the body is drawn cut through its middle with each layer's size; the 3D view is not changed while the panel is open (UC-1).
@ AC9 insert after AC8
+ A wall too thick for the part turns the preview red with the thinnest place outlined, and OK stays off until the wall fits (UC-1).
@ AC10 insert after AC9
+ A face picked for draft that cannot lean (for example one parallel to the pull plane) is named, and no step is added (UC-2).
@ AC11 insert after AC10
+ Make > Two-part enclosure adds Shell, Split and Lip as one group, and one Undo removes all three; each step can then be edited by itself (UC-3).
@ AC12 insert after AC11
+ Shell, Draft, Split and Fit are tools of 3D print and appear in its toolbar in that order, after the common tools (UC-1).

## Files

(none)
