---
id: F-FEAT-1.CR-2
target: F-FEAT-1
kind: clarification
version: 0.5.1
date: 2026-12-18
issue: "#232"
summary: "definition audit: criteria brought in line with what is built (#232)"
from: dd97beb17a72
to: 3835c25f131e
---

## Clauses

@ AC9 insert after AC8
+ A revolve takes an angle from 0.01° to 360° (360° by default) and, by default, the sketch's only construction line as its axis; a profile that crosses the axis is shown red and cannot be added, and the reason is given (UC-2).
@ AC10 insert after AC9
+ A sweep with no region picked uses a round profile of 10 mm diameter, and a path that bends tighter than the profile allows is refused with its reason, as are a loft whose profiles lie on one plane and a sweep or loft that cannot be built (UC-2).
@ N2 insert after N1
+ As built, an edge cannot yet be the axis or path, and the panel has no controls yet for following a face or for guide curves (C6, AC6): these are still to be built.

## Files

(none)
