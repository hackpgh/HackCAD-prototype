---
id: R-CAM-038.CR-2
target: R-CAM-038
kind: correction
version: pending
date: 2026-12-31
issue: 125
summary: "As built (#125): five operations for the night light; the mark for circuit boards is set in Machine setup; operations are made again with Update job"
from: 044bb8d8f7fd
to: 0d89410c6f6e
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-**Then** the first gives the four operations on that machine; the second asks for a machine and makes no job.
+**Then** the first gives the five operations on that machine (isolation, three hole sizes, outline); the second asks for a machine and makes no job.
--- a/prose.md
+++ b/prose.md
@@ -9,3 +9,3 @@
 
-**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. One file per side (SRC-16#p26) replaces the file per bit of SRC-21#p14 on machines that can change bits during a job. On a machine whose profile is incomplete, the job can be planned and simulated, but not posted. No machine is marked for boards until the space marks one, so HackCAD asks.
+**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. One file per side (SRC-16#p26) replaces the file per bit of SRC-21#p14 on machines that can change bits during a job. On a machine whose profile is incomplete, the job can be planned and simulated, but not posted. No machine is marked for boards until the space marks one, so HackCAD asks. As built (#125), the mark is set in Machine setup, and a copy of a machine does not take it over. The operations are made again when the member clicks Update job; until then the job is out of date, can be simulated and looked at, and is not posted.
 
```
