---
id: R-WOOD-014
title: Full-size turning template
status: active
version: pending
rev: 1
page: REQ.WOOD
slot: reqs
order: 14
source: [F-WOOD-5.C4, F-WOOD-5.C5, F-WOOD-5.AC3, F-WOOD-5.AC4]
constrained_by: [A-DRW-1, A-UI-1, M-DRW-1]
design: [DLG-WOOD-02.E1, DLG-WOOD-02.E2, DLG-WOOD-02.E3, DLG-WOOD-02.E4, DLG-WOOD-02.E5, DLG-WOOD-02.S1, DLG-WOOD-02.I2, DLG-WOOD-02.A1, DLG-WOOD-02.I1]
requires: [R-WOOD-013, R-DRW-001]
hash: 8daac512da92
pins: [specification@0.21.3]
refs: [A-DRW-1, A-UI-1]
---

C1: A-DRW-1 MUST draw the full profile at 1:1 with its centre line, a mark and number at every station, and the square part where there is one.
C2: A-DRW-1 MUST tile the drawing over pages of Letter or Tabloid with a 1/2 in margin and a 1/2 in overlap, with matching cross marks and "page 1 of 2" on every page; it MUST refuse a part that is wider than the paper, naming the larger paper when that is wide enough.
C3: A-DRW-1 MUST print on every page a check square of 1 in, or 25 mm in millimetre documents, with the words "This square is 1 in", or "This square is 25 mm".
C4: A-DRW-1 MUST print a table with each station's number, distance from the top and diameter.
C5: A-UI-1 MUST show the reminder to choose Actual size before the system's print window opens, every time.
C6: A-DRW-1 MUST use the same drawing for the PDF and for printing.
V1: The leg's template has two Letter pages, true lengths in the PDF, and a square that measures 1 in on paper.
