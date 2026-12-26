---
id: M-STOCK-1
title: Stock material
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 13
level: entity
realizes: [F-WOOD-1, F-WOOD-2, F-MACH-1, F-CAM-1]
hash: 397bf5d24773
---

F1: id: string · key — for example ply-3-4
F2: material: string — for example birch plywood, A36 steel or FR4 copper-clad
F3: form: enum — board, sheet, bar, plate, round, square, tube, angle or blank
F4: nominal: string — name size, such as 2×4
F5: actual: Size — real thickness, width and length
F6: grain: enum · optional — direction of the grain in the piece
F7: grade: string · optional — lumber grade, which sets the waste factor
F8: unitCost: decimal · optional — cost per piece, board foot or length
F9: source: enum — builtin, space or edited in this project
I1: Every actual size MUST be greater than zero
I2: Parts MUST be sized from actual, never from nominal
<!-- file: prose.md -->
Material as you buy it: a 2×4, a sheet of 3/4 in plywood, a flat bar, a copper-clad blank. It records both the name size and the real size (a 2×4 is 1.5 × 3.5 in; 3/4 in plywood is 23/32 in), because parts are cut from the real one (SRC-15#p6, SRC-15#p47). Members can correct sizes to match their supplier.
