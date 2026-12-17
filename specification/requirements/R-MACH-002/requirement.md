---
id: R-MACH-002
title: Tolerances on dimensions
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 2
source: [F-MACH-2.C1, F-MACH-2.AC4]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1, A-DRW-1]
design: [SCR-MACH-02.E1, SCR-MACH-02.E2, SCR-MACH-02.S2, SCR-MACH-02.I3]
requires: [R-DRW-004]
hash: 42b338240ed8
pins: [specification@0.10.28]
---

C1: A-DOC-1 MUST store on any driving sketch or feature dimension one tolerance: none, ± value, upper and lower deviation, two limits, or a fit code.
C2: A-PRM-1 MUST compute from every tolerance the smallest and the largest allowed size, and accept expressions for its values.
C3: A-DOC-1 MUST NOT change the geometry when a tolerance changes: the model keeps the nominal size.
C4: A-DOC-1 MUST refuse a tolerance whose upper limit is below its lower one, or a ± value below 0.
C5: A-DOC-1 MUST recompute two typed limits as deviations, and keep the deviations when the nominal size changes.
C6: A-DRW-1 MUST write tolerances as 22 ±0.05, 22 with +0.02 over −0.01, or 22.05 over 21.95, with as many decimals in both deviations as the finer one has.
C7: A-DRW-1 MUST bring the tolerance along when a dimension is imported to a sheet, and allow one on a dimension that exists only on the sheet.
V1: Each type gives the right limits and text, geometry never changes, and wrong input is refused.
