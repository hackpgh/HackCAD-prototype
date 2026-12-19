---
id: F-FEAT-1.CR-3
target: F-FEAT-1
kind: correction
version: 0.7.1
date: 2026-12-18
issue: "#254"
summary: "as built (#254): Revolve takes the X, Y or Z line of the origin in the profile's plane and the sketch's own x and y as its axis; they are drawn while Revolve is open, lit under the pointer and named in the panel, and a click that takes nothing says why in the hint bar"
from: 3835c25f131e
to: 74ee106a5e3b
---

## Clauses

@ AC9 edit
~ A revolve takes an angle from 0.01° to 360° (360° by default) and, by default, the sketch's only construction line as its [-axis;-]{+axis, and otherwise a line of the sketch, the sketch's own x or y, or an axis of the origin that lies in the sketch's plane;+} a profile that crosses the axis is shown red and cannot be added, and the reason is given (UC-2).
@ N2 edit
~ As built, an edge{+ of a body+} cannot yet be the axis or [-path,-]{+path (the axes of the origin and of the sketch can be the axis),+} and the panel has no controls yet for following a face or for guide curves (C6, AC6): these are still to be built.

## Files

(none)
