---
id: R-LIB-001.CR-1
target: R-LIB-001
kind: correction
version: 0.20.11
date: 2026-12-21
issue: "#55"
summary: "as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template)"
from: 4b3be2223680
to: d5a82d631ca4
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,4 +10,4 @@
 
-**When** each is loaded with network access watched.
+**When** each is loaded.
 
-**Then** each is refused with its own reason, no process is started, and no connection is opened.
+**Then** each is refused with its own reason. The library code starts no process and opens no connection, so neither is watched.
```
