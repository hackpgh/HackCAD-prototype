---
id: R-MACH-003.CR-1
target: R-MACH-003
kind: correction
version: pending
date: 2026-12-28
issue: "#85"
summary: "as built (#85): tolerances are kept as deviations beside the settings of a feature; which sizes take none; the table of fits names its source; own values, unknown side and sizes that leave the table"
from: 4d870acc5cea
to: 1b1d7f84538e
---

## Clauses

@ meta.constrained_by
- [A-PRM-1, A-UI-1]
+ [A-PRM-1, A-UI-1, A-DOC-1]
@ meta.design
- [SCR-MACH-02.E3, SCR-MACH-02.E4, SCR-MACH-02.E5, SCR-MACH-02.E6, SCR-MACH-02.S1, SCR-MACH-02.S3, SCR-MACH-02.I1, SCR-MACH-02.I2, UXR-MACH-001, SCR-MACH-02.A1]
+ [SCR-MACH-02.E3, SCR-MACH-02.E4, SCR-MACH-02.E5, SCR-MACH-02.E6, SCR-MACH-02.S1, SCR-MACH-02.S3, SCR-MACH-02.S4, SCR-MACH-02.I1, SCR-MACH-02.I2, UXR-MACH-001, SCR-MACH-02.A1]
@ C1 edit
~ A-PRM-1 MUST [-hold-]{+hold, with their source and the day it was read,+} the limit deviations of ISO 286-2 for the holes H7, H8, H9 and H11 and the shafts c11, d9, f7, g6, h6, k6, n6, p6 and s6, for sizes above 0 up to and including 120 mm.
@ C9 insert after C8
+ A-UI-1 MUST ask whether a diameter is a hole or a shaft where the model does not tell.
@ C10 insert after C9
+ A-DOC-1 MUST keep the code of a fit whose limits the member types over, so that the values are marked as own and the fit can be taken back.
@ C11 insert after C10
+ A-PRM-1 MUST keep the code of a fit when its size leaves the table, show it without limits, and say why.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: Own values, no side, and a size that grows
+verifies: [C9, C10, C11]
+---
+
+GoogleTest and Qt Test.
+
+**Given** a Ø22 bore with H7, a Ø22 circle in a sketch that is neither hole nor shaft yet, and a Ø22 shaft with g6,
+**when** the bore gets +0.03 and 0, the panel opens on the circle, and the shaft becomes 130,
+**then** the bore shows its own values beside H7 +0.021 / 0.000 with "Back to H7"; the panel asks "This is a hole / a shaft"; and the shaft still reads "Ø130 g6", with "Fits cover sizes above 0 and up to 120 mm".
--- a/prose.md
+++ b/prose.md
@@ -26,3 +26,7 @@
 
-**Rationale.** The first value, Ø22 H7 = 22.000 to 22.021, is in SRC-22#p15. The other check values are well known. The complete table must be typed in from ISO 286-2 and compared by a second person: values for codes not shown here are **to verify against the standard**, above all k6, n6, p6 and s6, which vary between size ranges. The choice of codes and the limit of 120 mm are assumed.
+A fit can be typed over: the panel then says "Your own values" with what the code would give, and one press takes the fit back. If a size grows out of the table later, its code stays, without limits, and the panel says why.
+
+**Where the values come from.** They are in `data/fits/iso-286.json`, typed in from IS 919 (Part 2):1993, the Indian edition that is identical with ISO 286-2:1988, read on 2026-12-28 at https://law.resource.org/pub/in/bis/S01/is.919.2.1993.pdf. They were compared with the tables of ANSI B4.2-1978 (R1994) at https://faculty.ksu.edu.sa/sites/default/files/fits_si_tables_ansi_b4.2-1978_r1994_1.pdf. Of 1188 values two differ, and both are misprints of that copy, as its own fit columns and the rows beside them show: d9 at 1 mm (0.995 for 0.955) and d9 at 12 mm (11.956 for 11.950). Every zone is also exactly as wide as its grade allows. The edition of 2010 calls itself technically revised and was not read, so TC-M1 stays open.
+
+**Rationale.** The first value, Ø22 H7 = 22.000 to 22.021, is in SRC-22#p15. The choice of codes and the limit of 120 mm are assumed. Holes K, M, N and P need a further rule (delta) and are left out, as are all other codes.
 
```
