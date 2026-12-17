---
id: M-SKT-1.CR-3
target: M-SKT-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 46680984961e
to: 8d24a6c4ca6c
---

## Clauses

@ F3 replace
- entities: list<SketchEntity> — points, lines, arcs, circles, ellipses, splines and text, each with an ID
+ entities: list<SketchEntity> — points, lines, arcs, circles, ellipses, splines and text, each with an ID; a projected entity also has `reference: true` and `source` — the step, the path of the two faces that meet in the edge, `hole` for a hole's name, and while the source is lost `lost: true` with `part`, and the fingerprint `seen` of what the edge looked like
@ F4 replace
- constraints: list<Constraint> — type, entity references, value or expression, driving or reference, and corner group
+ constraints: list<Constraint> — id, type, entity references, value, driving or reference (`driving: false`, only measures), hidden mark, and where it applies: `locked` (the position that Lock position holds), `position` (the ID of the first rule of one Lock position action, which a member sees as one rule), `turned` (which of the four angles between two lines) and `label` (where the label of a dimension stands, in mm from what it measures); the formula of a value stays in the formulas of the feature, by the ID of the rule; a corner group is stored as in I4

## Files

(none)
