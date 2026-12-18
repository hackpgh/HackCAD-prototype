---
id: SCR-SKETCH-02.CR-3
target: SCR-SKETCH-02
kind: revision
version: 0.11.0
date: 2026-12-18
issue: 241
summary: "SRC-38 (#241): a hovered row shows its geometry as SCR-SKETCH-01.S11 (E3)"
pins: [definition@0.5.1]
from: 2427f25ca960
to: 31717c134587
---

## Clauses

@ meta.satisfies
- [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6]
+ [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8]
@ meta.source
- [SRC-15#p40, SRC-18#p7]
+ [SRC-38, SRC-15#p40, SRC-18#p7]
@ E3 edit
~ Rule row | a sentence such as "Top edge is horizontal" or "Corners A are equal" with the rule's glyph | hover highlights the geometry it ties [-together;-]{+together as SCR-SKETCH-01.S11 shows it, and the row takes the hover background;+} click selects the rule

## Files

(none)
