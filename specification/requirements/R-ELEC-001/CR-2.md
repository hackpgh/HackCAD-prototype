---
id: R-ELEC-001.CR-2
target: R-ELEC-001
kind: correction
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions"
from: 83b23d710ff1
to: f26db5568dc3
---

## Clauses

@ meta.source
- [F-ELEC-3.C1, F-ELEC-3.AC1, F-ELEC-3.AC8, SRC-15#p45, SRC-15#p47]
+ [F-ELEC-3.C1, F-ELEC-3.AC1, F-ELEC-3.AC8, SRC-15#p45, SRC-15#p47, F-ELEC-3.AC14]
@ C10 insert after C9
+ A-ELEC-1 MUST open a project file that has no netlist and no layouts as one without a circuit, write neither key until the project has one, and keep the fields of a file that it does not know when it saves.
@ C11 insert after C10
+ A-ELEC-1 MUST refuse a project file, whole and with the fault named, whose netlist has more than 10,000 parts, 1,000 pins in a part, 50,000 nets or a name longer than 64 characters, that has more than 100 layouts, or whose layout names a netlist that the project does not have.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Older and broken project files
+verifies: [C10, C11]
+---
+
+GoogleTest (`tests/core/netlist_test.cpp`).
+
+**Given** a project saved before the netlist existed, one with unknown fields from a newer HackCAD, and files whose netlist or layouts break a limit or name another netlist.
+
+**When** each is opened and saved again.
+
+**Then** the first opens and saves without the two keys, the second keeps its unknown fields, and each broken one is refused whole with the fault named (`kept_in_the_document_and_absent_from_older_ones`, `broken_netlists_in_files_are_refused`).
--- a/prose.md
+++ b/prose.md
@@ -14 +14,3 @@
 **Verification.** Core tests load the night-light circuit, count it, merge nets, refuse the 5V to GND joint, and undo each step.
+
+**Files.** The netlist and layouts are two optional keys of the project file, so projects from before the circuit existed open and save unchanged and fields of newer versions survive (C10). A netlist is read from an untrusted file, so its size is bounded and what breaks a rule is refused whole (C11).
```
