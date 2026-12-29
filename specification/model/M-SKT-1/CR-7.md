---
id: M-SKT-1.CR-7
target: M-SKT-1
kind: correction
version: pending
date: 2026-12-28
issue: "#166"
summary: "as built (#166): the count and place limits of a sketch pattern, how its copies behave and which are refused, and how a pattern is stored in the sketch"
from: 2d5c6c203c6c
to: 4a7fe90772ef
---

## Clauses

@ F3 edit
~ entities: list<SketchEntity> — points, lines, arcs, circles, ellipses, splines and text, each with an ID;{+ a copy in a pattern also has `pattern` — the ID of its pattern, the entity it is `of`, and its `place` as two step numbers;+} a projected entity also has `reference: true` and `source` — the step, the path of the two faces that meet in the edge, `hole` for a hole's name, and while the source is lost `lost: true` with `part`, and the fingerprint `seen` of what the edge looked like
@ F15 insert after F14
+ patterns: list<Pattern> · optional — each with its originals, one or two directions (angle or the line it follows, count, spacing) or a centre with count and total angle, and the places that were broken out; the formulas of the numbers stay in the formulas of the feature
@ F16 insert after F15
+ lastPattern: int · optional — the highest number ever given to a pattern, as F10

## Files

(none)
