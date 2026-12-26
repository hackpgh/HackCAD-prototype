---
id: M-PART-1
title: Part
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 2
level: entity
realizes: [F-FAB-1, F-FEAT-6, F-WOOD-2]
hash: af1d633ae9fb
---

F1: id: string · key — for example part-3
F2: name: string — shown in the tree, cut list and BOM
F3: process: enum — print, cut, laser, cnc, cast, bought or ref
F4: grain: enum · optional — along length, along width or none, for parts cut from wood
F5: historyMarker: int · optional — how many features are active when the history is rolled back
F6: quantity: int — copies to make, when not given by instances
R1: features: → M-FEAT-1 (0..*) — in timeline order
R2: bodies: → M-BODY-1 (0..*) — the solids the features produce
R3: parameters: → M-PRM-1 (0..*) — part-scope values
R4: stock: → M-STOCK-1 (0..1) — what it is cut from
I1: A part with process ref MUST NOT appear in the BOM, cut list or exports
I2: Feature order MUST respect references: a feature can only use results of earlier features
<!-- file: prose.md -->
Something that gets made or bought: a plate, a drawer front, a printed bracket. It is an ordered list of features that produces one or more bodies. Its fabrication process, not the project type, decides which tools, checks and exporters fit it, which is how one project can mix wood, laser-cut and printed parts (SRC-15#p46).
