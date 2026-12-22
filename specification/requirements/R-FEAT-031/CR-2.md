---
id: R-FEAT-031.CR-2
target: R-FEAT-031
kind: correction
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions"
from: a259b83fe6a6
to: 5bb3037e720a
---

## Clauses

@ C6 insert after C5
+ A-UI-1 MUST show a strip thinner than the nozzle, or a gap too small to fold, as a red ghost with the reason of C3 or C4 and MUST NOT add the hinge.

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,13 @@
+---
+id: TC-3
+title: Red hinge
+verifies: [C6]
+---
+
+Qt Test (`tests/shell/viewport_print_features_test.cpp`, `aHingeThinnerThanTheNozzleIsRed`).
+
+**Given** two shells 2 mm apart and a printer with a 0.4 mm nozzle.
+
+**When** a strip of 0.3 mm is typed.
+
+**Then** the ghost is red with "Thinnest this printer can make is 0.4 mm" and Add is off; at 0.5 mm it is added.
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **As built (#136).** The step is `living_hinge` (`add_living_hinge`, `edit_living_hinge`). Too small a gap fails with "The gap must be at least … mm for the hinge to fold shut."; too thin a strip with "Thinnest this printer can make is … mm."
+
+**Refused.** The panel shows the refusal of C3 and C4 as a red ghost and does not add the hinge (C6).
```
