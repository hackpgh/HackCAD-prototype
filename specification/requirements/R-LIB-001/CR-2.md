---
id: R-LIB-001.CR-2
target: R-LIB-001
kind: correction
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions"
from: d5a82d631ca4
to: f4fdbe70cf38
---

## Clauses

@ meta.source
- [F-LIB-1.C2, F-LIB-1.C4, F-LIB-1.C6, F-LIB-3.C6, F-LIB-1.AC7]
+ [F-LIB-1.C2, F-LIB-1.C4, F-LIB-1.C6, F-LIB-3.C6, F-LIB-1.AC7, F-LIB-1.AC8]
@ C8 insert after C7
+ A-LIB-1 MUST go on loading the other parts of a library when a file is refused, for being too large, faulty, having an ID already taken, or holding a script or a link, and MUST list each refused file with its reason.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: One refused file does not stop the others
+verifies: [C8]
+---
+
+GoogleTest (`tests/core/library/api_test.cpp`, `part_test.cpp`).
+
+**Given** a space folder with one sound part and files that are faulty, 25 MB, hold a duplicate ID, or hold a script or a link.
+
+**When** the library is loaded.
+
+**Then** the sound part and the built-in parts are in it, and each refused file is listed with its reason (`reads_the_space_and_names_refused_files`, `the_space_and_the_member_add_parts`, `faulty_files_are_refused_with_their_reasons`).
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** The shipped parts and faulty files.
+
+**A bad file costs only itself.** A refused file is named with its reason and the rest of the library loads as usual (C8); the member never loses the shelf because of one file.
```
