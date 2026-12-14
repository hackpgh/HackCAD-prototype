---
id: F-FEAT-8
title: Fits and sockets on features
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 8
requires: [F-FEAT-1, F-FEAT-5, F-PRM-2]
source: [SRC-15#p19, SRC-15#p21, SRC-15#p24, SRC-18#p25, SRC-18#p26, SRC-25#p7, SRC-27#p7, SRC-27#p15]
hash: c61a23c83e60
pins: [definition@0.3.1]
---

G1: Printed parts fit together at the first try, because the gap comes from the member's own printer.
C1: A hole, pocket or inserted part can be given a fit by name: clearance, running, slip or press (Must, TU-3).
C2: The size of each fit is read from the printer or machine and the material, not typed into the model (Must, TU-3).
C3: A pocket can be shaped like the part it holds, with a depth and a fit.
C4: Applying a fit shows the gap enlarged (Should, UF-16).
C5: A small test piece with the same fit can be printed first, and its result is kept with the printer for every later project (Should, UF-16).
AC1: A socket 10 mm deep for the rail with a slip fit of 0.2 mm is 0.2 mm larger than the rail all round (UC-1) (SRC-27#p7, step 6).
AC2: A press fit for a 22 mm bearing gives a bore of 21.95 mm (UC-1) (SRC-27#p15, step 14).
AC3: The bin's foot made with a clearance fit is 0.25 mm smaller all round than the cell, and an enlarged view of the gap opens by itself (UC-1) (SRC-25#p7, step 6).
AC4: When a test result changes the printer's slip value, every slip fit in the project follows (UC-2).
AC5: Swapping the held part for another size resizes its socket (UC-1).
