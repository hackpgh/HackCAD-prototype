---
id: R-CAM-037
title: Height map for shallow cuts
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 37
source: [F-CAM-6.AC5, F-CAM-6.C5]
constrained_by: [A-CAM-1, A-CAM-3, A-PROF-1]
design: [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.I2]
requires: [R-CAM-035, R-CAM-025, R-CAM-029]
hash: 0431e40e2dcb
---

C1: A-CAM-1 MUST offer a grid of 5 x 3 points by default, from 2 x 2 to 20 x 20, over the area to be isolated.
C2: A-CAM-3 MUST write a probing file only for a profile with probe support and a probe block in its template.
C3: A-CAM-3 MUST use the manual Z-touch steps otherwise.
C4: A-CAM-3 MUST move between probe points at the safe height.
C5: A-CAM-3 MUST limit each probing move to 3 mm below zero, with the spindle off.
C6: A-CAM-1 MUST accept results from a file with X, Y and Z per line, or typed values.
C7: A-CAM-1 MUST refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
C8: A-CAM-1 MUST correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm.
C9: A-CAM-1 MUST apply the height map only to isolation cuts.
C10: A-CAM-1 MUST NOT extrapolate beyond the grid; the job is refused when isolation lies outside it.
C11: A-CAM-3 MUST block posting while a height map is on and incomplete.
C12: A-CAM-3 MUST discard the height map when the zero, the blank or the machine changes.
V1: On a tilted test plane, the isolation's depth below the surface stays the same over the whole board.
<!-- file: TC-1.md -->
---
id: TC-1
title: A tilted blank
verifies: [C1, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** an 80 x 60 mm area whose height falls by 0.4 mm over X, measured on 5 x 3 points.

**When** isolation at 0.1 mm is made.

**Then** every point of the path is 0.1 mm below the plane within 0.01, and drilling and the outline are not changed.
<!-- file: TC-2.md -->
---
id: TC-2
title: Probe or by hand
verifies: [C2, C3, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** profiles with a probe and a test probe block, with a probe and no block, and without a probe.

**When** the height map is started on each.

**Then** the first gives a file with 15 points, travel at the safe height, probing no lower than -3 mm and no spindle start; the other two show the manual steps.
<!-- file: TC-3.md -->
---
id: TC-3
title: Wrong results
verifies: [C6, C7, C10]
---

**Runner.** GoogleTest (core)

**Given** files with 14 points, a NaN, a point 2 mm off the grid, and one at -2.4 mm; and a grid smaller than the copper.

**When** each is loaded.

**Then** each is refused, and the point is named; the last is refused for lying outside.
<!-- file: TC-4.md -->
---
id: TC-4
title: Incomplete or out of date
verifies: [C11, C12]
---

**Runner.** GoogleTest (core)

**Given** a map with 11 of 15 points, and a complete one after which the zero is moved.

**When** the job is posted.

**Then** both are refused; turning the height map off allows a flat cut after a new simulation.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Manual Z-touch
verifies: [C2, C3, C8, C9]
---

**Runner.** manual, on the machine

**Given** a copper blank with a 0.2 mm shim under one corner, on a machine without a probe, with a multimeter as the touch signal.

**When** the 15 points are measured, and a test pattern is cut.

**Then** the width of the lines is the same over the whole board within 0.05 mm.
<!-- file: prose.md -->
**Requirement.** Copper-clad is never perfectly flat. Its height is measured on a grid, and the isolation cut follows it. A machine with a probe measures by itself; without one the member lowers the bit by hand at each point.

- The toolpath engine must offer a grid of 5 x 3 points by default, from 2 x 2 to 20 x 20, over the area to be isolated.
- The G-code post must write a probing file only for a profile with probe support and a probe block in its template, and must use the manual Z-touch steps otherwise.
- The G-code post must move between probe points at the safe height, and must limit each probing move to 3 mm below zero, with the spindle off.
- The toolpath engine must accept results from a file with X, Y and Z per line, or typed values, and must refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
- The toolpath engine must correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm, and must apply the height map only to isolation cuts.
- The toolpath engine must not extrapolate beyond the grid; the job is refused when isolation lies outside it.
- The G-code post must block posting while a height map is on and incomplete, and must discard the height map when the zero, the blank or the machine changes.

**Rationale.** UF-63 asks for the fallback without a probe, and SRC-19#p25 uses a 5 x 3 grid on the Genmitsu, whose profile records a probe. Which probe command the space's own controller expects is as unknown as its bit-change command, so it too must come from the template; until then the manual steps are used. A map of another blank is worse than none. The limits are assumed.

**Verification.** GoogleTest with a tilted plane and wrong results; a manual test on the machine. On a tilted test plane, the isolation's depth below the surface stays the same over the whole board.
