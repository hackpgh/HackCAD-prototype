---
id: M-SKT-1.CR-6
target: M-SKT-1
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Overlays may show a library part; polygons are stored (#354)
from: d0a0f7140776
to: 2d5c6c203c6c
---

## Clauses

@ F7 replace
- overlays: list<SketchUse> · optional — other sketches shown as violet reference lines
+ overlays: list<Overlay> · optional — references shown as violet lines: another sketch, or the shape of a library part with the part, its version, size, settings, side and whether with inner edges; each with its quarter turns, mirror, shift, whether hidden or lost, the shapes copied out of it, and the name once there is no source
@ F13 insert after F12
+ polygons: list<Polygon> · optional — the shapes that keep their number of sides
@ F14 insert after F13
+ lastOverlay: int · optional — the highest number ever given to an overlay, as F10

## Files

(none)
