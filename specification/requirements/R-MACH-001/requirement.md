---
id: R-MACH-001
title: Metal stock library
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 1
source: [F-MACH-1.C1, F-MACH-1.C2, F-MACH-1.AC1, F-MACH-1.AC2, F-MACH-1.AC3]
constrained_by: [A-LIB-1, A-EVAL-1, A-DOC-1, M-STOCK-1]
design: [SCR-MACH-01.E1, SCR-MACH-01.E2, SCR-MACH-01.E3, SCR-MACH-01.E4, SCR-MACH-01.S1, SCR-MACH-01.S2, SCR-MACH-01.I1, SCR-MACH-01.I2, SCR-MACH-01.A1]
requires: [R-WOOD-001, R-WOOD-002]
hash: fac1b9bcdde3
pins: [specification@0.10.27]
---

C1: A-LIB-1 MUST hold metal stock in the shapes flat bar, plate, round, square, tube (round and square) and angle, each with its section sizes, the alloys it comes in, and the source of its sizes.
C2: A-LIB-1 MUST ship at least five inch and five metric sizes for each shape, among them flat bar 1/4 × 2 in and 6 × 50 mm, and the alloys aluminium 6061-T6, steel 1018, stainless 304 and brass 360.
C3: A-EVAL-1 MUST make from a section and a length a solid with the exact section, hollow for tube, and with square corners for angle.
C4: A-EVAL-1 MUST refuse a length that is not greater than 0, and a tube whose wall is half its width or more.
C5: A-DOC-1 MUST store the stock and the alloy on the part, give it the process cnc in Machining projects, and offer stock.thickness and stock.width as for wood.
C6: A-LIB-1 MUST let a space add and override sizes in the same way as for lumber.
V1: Each shape in both unit systems gives the right section area, and stock and alloy stay on the part.
