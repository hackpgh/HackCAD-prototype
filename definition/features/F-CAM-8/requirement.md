---
id: F-CAM-8
title: PCB isolation milling
status: active
version: 0.3.0
rev: 1
page: FEAT.CAM
slot: features
order: 8
source: [SRC-15#p7, SRC-15#p10, SRC-15#p20, SRC-16#p26, SRC-19#p25, SRC-21#p14, SRC-31]
requires: [F-CAM-5]
hash: 324a65fcbd85
refs: [UC-1, UC-2, UC-3]
---

G1: A member can mill a one- or two-sided circuit board on the space's desktop CNC without planning the cuts.
C1: Isolation, drilling and outline cuts are made from copper layers, with imported SVG or DXF layers accepted as a fallback (EL-3, Must).
C2: Isolation width follows from the V-bit, its depth, the number of passes and their overlap (SRC-16#p26, Must).
C3: Each hole size has its own drilling pass, and the board outline is cut last with tabs (SRC-21#p14, step 12, Must).
C4: A double-sided board uses a flipped setup with registration pins (EL-3, Must).
C5: One action turns a board designed in HackCAD into a ready job that follows later edits to the board (SRC-16#p26, Must).
C6: Gaps too narrow for the bit are marked on the board, and traces of different nets that touch stop the job from being posted (SRC-16#p26, SRC-15#p32, Must).
AC1: The night-light board gives four operations in this order: isolation, 0.9 mm drills, 1.0 mm drills, outline (SRC-21#p14, step 12) (UC-1).
AC2: The double-sided handheld board gives two setups with registration pins that simulate with 0 warnings and post one file per side on a machine whose profile is Ready and that can change tools during a job (SRC-19#p25, step 22) (UC-2).
AC3: A gap narrower than the bit's cut is marked on the board with both widths, and a finer bit is offered (UC-1).
AC4: Moving a trace after the job is made updates the isolation cut and requires a new simulation (UC-1).
AC5: The same board imported as SVG or DXF copper layers gives the same cuts (UC-3).
