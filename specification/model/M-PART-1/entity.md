---
id: M-PART-1
title: Part
status: active
version: pending
rev: 1
page: ARCH.2
slot: entities
order: 2
level: entity
realizes: [F-FAB-1, F-FEAT-6, F-WOOD-2]
hash: fe5c71bedc0c
refs: [M-BODY-1, M-FEAT-1, M-PRM-1, M-STOCK-1]
---

F1: id: string · key — for example part-3
F2: name: string — shown in the tree, cut list and BOM
F3: process: enum — print, cut, laser, cnc, cast, bought or ref
F4: grain: enum · optional — length or width, for a part cut from a stock; kept on the step `stock_cut` that the part starts with, when nobody picks one it is made with that of the stock, and a material without grain gets none
F5: historyMarker: int · optional — how many features are active when the history is rolled back
F6: quantity: int — copies to make, when not given by instances
R1: features: → M-FEAT-1 (0..*) — in timeline order
R2: bodies: → M-BODY-1 (0..*) — the solids the features produce
R3: parameters: → M-PRM-1 (0..*) — part-scope values
R4: stock: → M-STOCK-1 (0..1) — what it is cut from
I1: A part with process ref MUST NOT appear in the BOM, cut list or exports
I2: Feature order MUST respect references: a feature can only use results of earlier features
