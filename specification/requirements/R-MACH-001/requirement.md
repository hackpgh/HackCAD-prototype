---
id: R-MACH-001
title: Metal stock library
status: active
version: pending
rev: 1
page: REQ.MACH
slot: reqs
order: 1
source: [F-MACH-1.C1, F-MACH-1.C2, F-MACH-1.AC1, F-MACH-1.AC2, F-MACH-1.AC3]
constrained_by: [A-LIB-1, A-EVAL-1, A-DOC-1, A-WOOD-1, M-STOCK-1]
design: [SCR-MACH-01.E1, SCR-MACH-01.E2, SCR-MACH-01.E3, SCR-MACH-01.E4, SCR-MACH-01.S1, SCR-MACH-01.S2, SCR-MACH-01.I1, SCR-MACH-01.I2, SCR-MACH-01.A1]
requires: [R-WOOD-001, R-WOOD-002]
hash: e7f8178b340a
pins: [specification@0.21.3]
refs: [A-DOC-1, A-EVAL-1, A-LIB-1, A-WOOD-1]
---

C1: A-LIB-1 MUST hold metal stock in the shapes flat bar, plate, round, square, tube (round and square) and angle, each size with its section, the alloys that its source names for it, and that source.
C2: A-LIB-1 MUST ship at least five inch and five metric sizes for each shape, among them flat bar 1/4 × 2 in and 6 × 50 mm, and offer aluminium 6061-T6, steel 1018, stainless 304 and brass 360 where the source sells them, and otherwise the alloy that it does sell.
C3: A-EVAL-1 MUST make from a section and a length a solid with the exact section, hollow for tube, and with square corners for angle.
C4: A-EVAL-1 MUST refuse a length that is not greater than 0, a tube whose wall is half its width or more, and an angle whose metal is as thick as its leg or more.
C5: A-DOC-1 MUST store the stock and the alloy on the part, give it the process cnc, and offer stock.thickness, of all shapes but plate stock.width, and of a tube stock.wall.
C6: A-LIB-1 MUST let a space and a member add and override sizes in the same way as for lumber; a size of their own may be chosen in every alloy that the library knows.
C7: A-DOC-1 MUST make with add_stock_bar a part from a stock and a length, and from a plate also a width, at the origin of an empty project and otherwise beside what is there, and change it with edit_stock_bar; the part follows its stock when that is changed.
C8: A-WOOD-1 MUST keep metal out of the lumber order, the sheet layout, board feet and grain, and list its parts in the cut list below the wood, as made another way.
V1: Each shape in both unit systems gives the right section area, and stock and alloy stay on the part.
