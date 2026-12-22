---
id: R-ELEC-002.CR-1
target: R-ELEC-002
kind: correction
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions"
from: 64f10bdf1eea
to: 0632b0eab461
---

## Clauses

@ meta.source
- [F-ELEC-3.AC13, F-ELEC-3.C12, SRC-28#p18, SRC-29#p7]
+ [F-ELEC-3.AC13, F-ELEC-3.C12, SRC-28#p18, SRC-29#p7, F-ELEC-3.AC15]
@ meta.constrained_by
- [A-ELEC-1, A-XCH-1]
+ [A-ELEC-1, A-XCH-1, A-UI-1]
@ C7 insert after C6
+ A-UI-1 MUST show File > Export circuit… only in an electronics project, and grey with the reason "The circuit has no parts yet." until the circuit has a part.

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,13 @@
+---
+id: TC-3
+title: The menu entry waits for a part
+verifies: [C7]
+---
+
+Qt Test (`tests/shell/circuit_export_mode_test.cpp`).
+
+**Given** an electronics project without parts, and a project of another type.
+
+**When** the File menu is looked at, then a part is added.
+
+**Then** the entry is absent in the other project, grey with "The circuit has no parts yet." while there is no part, and enabled after the first part.
--- a/prose.md
+++ b/prose.md
@@ -11 +11,3 @@
 **Verification.** Core tests export the night light, parse the JSON again, compare it with the netlist, and compare the bytes of two exports on all three platforms.
+
+**Menu.** Until the breadboard view is built, the export sits in the File menu and the command search, only in electronics projects, and is grey with its reason while the circuit has no part (C7).
```
