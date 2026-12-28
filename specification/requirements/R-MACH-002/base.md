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
pins: [specification@0.21.3]
---

C1: A-DOC-1 MUST store on any driving sketch or feature dimension one tolerance: none, ± value, upper and lower deviation, two limits, or a fit code.
C2: A-PRM-1 MUST compute from every tolerance the smallest and the largest allowed size, and accept expressions for its values.
C3: A-DOC-1 MUST NOT change the geometry when a tolerance changes: the model keeps the nominal size.
C4: A-DOC-1 MUST refuse a tolerance whose upper limit is below its lower one, or a ± value below 0.
C5: A-DOC-1 MUST recompute two typed limits as deviations, and keep the deviations when the nominal size changes.
C6: A-DRW-1 MUST write tolerances as 22 ±0.05, 22 with +0.02 over −0.01, or 22.05 over 21.95, with as many decimals in both deviations as the finer one has.
C7: A-DRW-1 MUST bring the tolerance along when a dimension is imported to a sheet, and allow one on a dimension that exists only on the sheet.
V1: Each type gives the right limits and text, geometry never changes, and wrong input is refused.
<!-- file: TC-1.md -->
---
id: TC-1
title: Limits of each type
verifies: [C1, C2, C3, C5]
---

GoogleTest.

**Given** a 22 mm dimension,
**when** it gets ±0.05; +0.02 −0.01; limits 22.05 and 21.95; and then, with the last one, becomes 30,
**then** the limits are 21.95–22.05; 21.99–22.02; 21.95–22.05; 29.95–30.05; and the body's volume changes only with the last step.
<!-- file: TC-2.md -->
---
id: TC-2
title: Refusals
verifies: [C4]
---

Qt Test.

**Given** the panel on that dimension,
**when** limits 21.9 over 22.1 and ±(−0.1) are typed,
**then** the first shows "The larger size goes on top", the second is refused, and the former tolerance remains after Esc.
<!-- file: TC-3.md -->
---
id: TC-3
title: Text on a sheet
verifies: [C6, C7]
---

GoogleTest.

**Given** dimensions with ±0.05, with +0.02 −0.005, and limits, and one made on the sheet,
**when** they are imported and the last gets ±0.1,
**then** the texts are `22 ±0.05`; `22` with `+0.020` over `−0.005`; `22.05` over `21.95`; and the last shows ±0.1 without changing the model.
<!-- file: prose.md -->
**Requirement.** A dimension can have no tolerance, a ± value, separate plus and minus values, two limits, or a fit code. HackCAD always shows the smallest and largest size that result. The model itself keeps the plain size. If that size changes later, the plus and minus values stay; limits typed as two sizes are kept as their distance from the plain size. An upper limit below the lower one is refused. On drawings a tolerance looks like 22 ±0.05, or 22 with +0.02 above −0.01, or 22.05 above 21.95. It comes along when a dimension is imported, and can also be put on a dimension made on the sheet.

**Rationale.** Keeping the geometry at its plain size is usual: the machinist aims within the limits (SRC-22#p15). Keeping the deviations when the size changes is assumed.

**Verification.** GoogleTest for limits and texts, Qt Test for the panel.
