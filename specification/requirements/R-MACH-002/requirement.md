---
id: R-MACH-002
title: Tolerances on dimensions
status: active
version: pending
rev: 2
page: REQ.MACH
slot: reqs
order: 2
source: [F-MACH-2.C1, F-MACH-2.AC4]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1, A-DRW-1]
design: [SCR-MACH-02.E1, SCR-MACH-02.E2, SCR-MACH-02.S2, SCR-MACH-02.I3, SCR-DRAW-01.E7]
requires: [R-DRW-004]
hash: b0fb70b91bca
pins: [specification@0.21.3]
refs: [A-DOC-1, A-DRW-1, A-PRM-1]
---

C1: A-DOC-1 MUST store on any driving sketch or feature dimension that is a length or an angle one tolerance: none, ± value, upper and lower deviation, two limits, or a fit code.
C2: A-PRM-1 MUST compute from every tolerance the smallest and the largest allowed size, and accept expressions for its values.
C3: A-DOC-1 MUST NOT change the geometry when a tolerance changes: the model keeps the nominal size.
C4: A-DOC-1 MUST refuse a tolerance whose upper limit is below its lower one, or a ± value below 0.
C5: A-DOC-1 MUST recompute two typed limits as deviations, and keep the deviations when the nominal size changes.
C6: A-DRW-1 MUST write tolerances as 22 ±0.05, 22 with +0.02 over −0.01, or 22.05 over 21.95, with as many decimals in both deviations as the finer one has.
C7: A-DRW-1 MUST bring the tolerance along when a dimension is imported to a sheet, and allow one on a dimension that exists only on the sheet.
C8: A-DOC-1 MUST refuse a tolerance, with the reason, on a number without a unit, the size of a thread, a dimension that only measures, and a hole whose size follows the part that goes in.
C9: A-DRW-1 MUST refuse a tolerance of its own on a sheet dimension that comes from the model, and say that the size in the model takes it.
V1: Each type gives the right limits and text, geometry never changes, and wrong input is refused.
