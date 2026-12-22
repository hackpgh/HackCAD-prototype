---
id: R-FEAT-032.CR-2
target: R-FEAT-032
kind: correction
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions"
from: 15c69bd3f4dc
to: 348a36525949
---

## Clauses

@ meta.source
- [F-FEAT-12.AC1, F-FEAT-12.C3, F-FEAT-12.C6]
+ [F-FEAT-12.AC1, F-FEAT-12.C3, F-FEAT-12.C6, F-FEAT-12.AC6, F-FEAT-12.AC7]
@ C7 insert after C6
+ A-UI-1 MUST show a spring without room for its turns and travel as a red ghost with the missing length of C5, and MUST NOT add it.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Red spring
+verifies: [C7]
+---
+
+Qt Test (`tests/shell/viewport_print_features_test.cpp`, `aSpringWithoutRoomIsRed`).
+
+**Given** a liner with 27.2 mm of room and a travel of 30 mm.
+
+**When** the spring is set up.
+
+**Then** the ghost is red with "The spring needs 12 mm more room for this travel" and Add is off.
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **As built (#136).** The step is `spring` (`add_spring`, `edit_spring`); a travel must be given. The panel starts with 4 turns, as in TC-1, and 10 mm of travel: the documents give no defaults for these, so they are conservative choices of the build. The view `print_feature_sizes` gives the printer's nozzle, slip fit and print-in-place gap the panel suggests.
+
+**Refused.** The panel shows the missing length of C5 as a red ghost and does not add the spring (C7).
```
