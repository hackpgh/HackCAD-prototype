---
id: R-MACH-003
title: ISO 286 fits
status: active
version: pending
rev: 1
page: REQ.MACH
slot: reqs
order: 3
source: [F-MACH-2.C2, F-MACH-2.C3, F-MACH-2.AC1, F-MACH-2.AC2, F-MACH-2.AC3]
constrained_by: [A-PRM-1, A-UI-1, A-DOC-1]
design: [SCR-MACH-02.E3, SCR-MACH-02.E4, SCR-MACH-02.E5, SCR-MACH-02.E6, SCR-MACH-02.S1, SCR-MACH-02.S3, SCR-MACH-02.S4, SCR-MACH-02.I1, SCR-MACH-02.I2, UXR-MACH-001, SCR-MACH-02.A1]
requires: [R-MACH-002]
hash: 1b1d7f84538e
pins: [specification@0.21.3]
refs: [A-DOC-1, A-PRM-1, A-UI-1]
---

C1: A-PRM-1 MUST hold, with their source and the day it was read, the limit deviations of ISO 286-2 for the holes H7, H8, H9 and H11 and the shafts c11, d9, f7, g6, h6, k6, n6, p6 and s6, for sizes above 0 up to and including 120 mm.
C2: A-PRM-1 MUST pick the size range by the rule "over … up to and including …", so that 18 mm lies in the range 10–18 and 18.001 mm in 18–30.
C3: A-PRM-1 MUST give for a hole, a shaft or a pair the limits in mm, and for a pair the smallest and largest gap, negative for an overlap.
C4: A-PRM-1 MUST convert an inch size to mm, look it up, and give the limits in inches to four decimals.
C5: A-UI-1 MUST list pairs by purpose: Loose running H11/c11, Free running H9/d9, Running H8/f7, Sliding H7/g6, Locating H7/h6, Locating, light tap H7/k6, Locating, tight H7/n6, Press H7/p6 and Heavy press H7/s6, each with a line of use.
C6: A-UI-1 MUST offer only hole codes for a hole, only shaft codes for a shaft, and no fits for anything that is not round.
C7: A-PRM-1 MUST refuse sizes outside the table, naming the range, and codes that it does not hold, naming those it does.
C8: A-UI-1 MUST show the code with the size on the model and the sheet, as Ø22 H7.
C9: A-UI-1 MUST ask whether a diameter is a hole or a shaft where the model does not tell.
C10: A-DOC-1 MUST keep the code of a fit whose limits the member types over, so that the values are marked as own and the fit can be taken back.
C11: A-PRM-1 MUST keep the code of a fit when its size leaves the table, show it without limits, and say why.
V1: The check values below are met exactly, ranges split at the right sizes, and the list gives codes by purpose.
