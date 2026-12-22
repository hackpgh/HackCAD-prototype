---
id: R-LIB-002.CR-1
target: R-LIB-002
kind: correction
version: 0.20.11
date: 2026-12-21
issue: "#55"
summary: "as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template)"
from: d275b755a51c
to: cb5ca568bc4b
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a Woodworking project, whose shelves do not include Motion.
+**Given** a Woodworking project, whose shelves do not include Motion, and a NEMA 17 stepper on the Motion shelf of the member's library folder in a temporary folder.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** the text of C6 with nema 99 is shown, and each of the three actions works.
+**Then** the text of C6 with nema 99 is shown; Show all shelves clears the search and shows All shelves, Import STEP opens the import, and Reference box, not built yet, is disabled and says so.
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-GoogleTest on the hardware-floor runner, with the network switched off.
+GoogleTest. The library code opens no connection, so the network is not switched off.
 
```
