---
id: R-MACH-003
title: ISO 286 fits
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 3
source: [F-MACH-2.C2, F-MACH-2.C3, F-MACH-2.AC1, F-MACH-2.AC2, F-MACH-2.AC3]
constrained_by: [A-PRM-1, A-UI-1]
design: [SCR-MACH-02.E3, SCR-MACH-02.E4, SCR-MACH-02.E5, SCR-MACH-02.E6, SCR-MACH-02.S1, SCR-MACH-02.S3, SCR-MACH-02.I1, SCR-MACH-02.I2, UXR-MACH-001, SCR-MACH-02.A1]
requires: [R-MACH-002]
hash: 4d870acc5cea
pins: [specification@0.21.3]
---

C1: A-PRM-1 MUST hold the limit deviations of ISO 286-2 for the holes H7, H8, H9 and H11 and the shafts c11, d9, f7, g6, h6, k6, n6, p6 and s6, for sizes above 0 up to and including 120 mm.
C2: A-PRM-1 MUST pick the size range by the rule "over … up to and including …", so that 18 mm lies in the range 10–18 and 18.001 mm in 18–30.
C3: A-PRM-1 MUST give for a hole, a shaft or a pair the limits in mm, and for a pair the smallest and largest gap, negative for an overlap.
C4: A-PRM-1 MUST convert an inch size to mm, look it up, and give the limits in inches to four decimals.
C5: A-UI-1 MUST list pairs by purpose: Loose running H11/c11, Free running H9/d9, Running H8/f7, Sliding H7/g6, Locating H7/h6, Locating, light tap H7/k6, Locating, tight H7/n6, Press H7/p6 and Heavy press H7/s6, each with a line of use.
C6: A-UI-1 MUST offer only hole codes for a hole, only shaft codes for a shaft, and no fits for anything that is not round.
C7: A-PRM-1 MUST refuse sizes outside the table, naming the range, and codes that it does not hold, naming those it does.
C8: A-UI-1 MUST show the code with the size on the model and the sheet, as Ø22 H7.
V1: The check values below are met exactly, ranges split at the right sizes, and the list gives codes by purpose.
<!-- file: TC-1.md -->
---
id: TC-1
title: Check values
verifies: [C1, C3]
---

GoogleTest.

**Given** ISO 286-2 values for H7, g6 and h6 as in the table above,
**when** each is looked up at 5, 8, 15, 22 and 40 mm,
**then** all limits match exactly; for 22 mm H7/g6 the hole is 22.000–22.021, the shaft 21.980–21.993 and the gap 0.007–0.041; for 22 mm H7/h6 the gap is 0–0.034.
<!-- file: TC-2.md -->
---
id: TC-2
title: Edges of the ranges
verifies: [C2, C7]
---

GoogleTest.

**Given** H7,
**when** 18, 18.001, 30, 120, 120.5 and 0 mm are looked up, and the code H6,
**then** the upper deviations are 18, 21 and 21 µm, 120 is accepted, 120.5 and 0 are refused with "Fits cover … up to 120 mm", and H6 is refused with the list of hole codes.
<!-- file: TC-3.md -->
---
id: TC-3
title: Inches
verifies: [C4]
---

GoogleTest.

**Given** a 7/8 in bore (22.225 mm),
**when** H7 is chosen,
**then** the limits are 0.8750 and 0.8758 in.
<!-- file: TC-4.md -->
---
id: TC-4
title: By purpose
verifies: [C5, C6, C8]
---

Qt Test.

**Given** a Ø22 bore, a Ø22 shaft and a straight 22 mm edge,
**when** the panel opens on each, and Sliding is chosen on the first two,
**then** the bore offers hole codes and reads "Ø22 H7", the shaft reads "Ø22 g6", and Fit is grey on the edge with "Fits are for holes and shafts".
<!-- file: TC-M1.md -->
---
id: TC-M1
title: The whole table
verifies: [C1]
---

Manual, before release 0.2.

A second person compares the data file with a printed copy of ISO 286-2, every code and range up to 120 mm, and signs the file's header with the edition used.
<!-- file: prose.md -->
**Requirement.** For a hole or a shaft up to 120 mm, the member picks a purpose or a code:

| Purpose | Code | Use |
|---|---|---|
| Loose running | H11/c11 | dirty or rough machinery |
| Free running | H9/d9 | turns fast, precision not needed |
| Running | H8/f7 | turns and stays centred |
| Sliding | H7/g6 | slides by hand, almost no play |
| Locating | H7/h6 | fits together by hand, comes apart |
| Locating, light tap | H7/k6 | needs a tap, comes apart |
| Locating, tight | H7/n6 | needs a press, can come apart |
| Press | H7/p6 | pressed, stays |
| Heavy press | H7/s6 | pressed or shrunk on, permanent |

The limits appear at once: a 22 mm bore with H7 may measure 22.000 to 22.021 mm. For a pair the smallest and largest gap is shown; for 22 mm H7/g6 that is 0.007 to 0.041 mm. Inch sizes are converted and shown with four decimals. Fits are offered only on round features, and only for sizes in the table.

Check values in micrometres, from ISO 286-2 (upper / lower):

| Size | H7 | g6 | h6 |
|---|---|---|---|
| 3–6 | +12 / 0 | −4 / −12 | 0 / −8 |
| 6–10 | +15 / 0 | −5 / −14 | 0 / −9 |
| 10–18 | +18 / 0 | −6 / −17 | 0 / −11 |
| 18–30 | +21 / 0 | −7 / −20 | 0 / −13 |
| 30–50 | +25 / 0 | −9 / −25 | 0 / −16 |

**Rationale.** The first value, Ø22 H7 = 22.000 to 22.021, is in SRC-22#p15. The other check values are well known. The complete table must be typed in from ISO 286-2 and compared by a second person: values for codes not shown here are **to verify against the standard**, above all k6, n6, p6 and s6, which vary between size ranges. The choice of codes and the limit of 120 mm are assumed.

**Verification.** GoogleTest on the check values; a manual check on the full table.
