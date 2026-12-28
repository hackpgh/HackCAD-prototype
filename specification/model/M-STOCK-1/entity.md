---
id: M-STOCK-1
title: Stock material
status: active
version: pending
rev: 3
page: ARCH.2
slot: entities
order: 13
level: entity
realizes: [F-WOOD-1, F-WOOD-2, F-MACH-1, F-CAM-1]
hash: b202cf5cbc74
refs: [F-CAM-1, M-DOC-1]
---

F1: id: string · key — for example plywood-3-4
F2: material: string — for example birch plywood, FR4 copper-clad, or of metal the alloy, such as Steel 1018
F3: form: enum — board, rough (a rough board), sheet, bar (a flat one), plate, round, square, round_tube, square_tube or angle; blanks come with F-CAM-1
F4: nominal: Size — the thickness and width it is sold as
F5: actual: Size — real thickness, width and length; a tube has a wall too, metal has no length and a plate no width
F6: grain: bool — whether the direction it lies in matters; it runs along the length
F7: grade: string · optional — lumber grade, as information; the waste factor is one setting of the project (M-DOC-1 F20)
F8: unitCost: decimal · optional — cost per piece, board foot or length
F9: owner: enum — builtIn, space or mine: whose word counts for the sizes in the library
F10: source: string — where the sizes come from, with an optional link to the standard
F11: note: string · optional — what to know before relying on the sizes, such as that they are not confirmed
F12: sold: string — what the shop calls its size, such as 3/4 in, 2×4 or 4/4
F13: milled: object · optional — in a project, what a rough board is milled to: thickness or square, and a formula
F14: library: Size · optional — in a project, the actual sizes before the first change there
F15: alloys: list of string · optional — in the library, of a metal: what its source sells it in; the project's copy has the chosen one as its material
F16: unit: enum · optional — in the library: in or mm, the one that it is sold by
I1: Every actual size that a form has MUST be greater than zero
I2: Parts MUST be sized from actual, never from nominal
