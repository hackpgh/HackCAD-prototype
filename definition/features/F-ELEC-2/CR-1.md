---
id: F-ELEC-2.CR-1
target: F-ELEC-2
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 6f67a27357d6
to: 06864cec7a50
---

## Clauses

@ AC9 edit
~ The night light board goes to milling as isolation, 0.9 mm drills, 1.0 mm drills and outline, in that order, as one G-code file on [-the-]{+a+} [-Genmitsu;-]{+machine that can change tools during a job;+} a double-sided board gives one file per side (UC-4) (SRC-21#p14, step 12; SRC-19#p25, step 22; SRC-31).
@ N1 edit
~ SRC-21#p14 writes one G-code file per tool change. [-SRC-31-]{+That+} [-replaces-]{+stays the behaviour for a machine+} that [-for-]{+cannot+} [-the Genmitsu: its controller changes-]{+change+} tools [-mid-job-]{+during+} [-and-]{+a+} [-its-]{+job;+} [-bitsetter-]{+on+} [-restores-]{+any+} [-Z, so-]{+other,+} a board job is one file per [-side.-]{+side (SRC-16#p26).+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,2 @@
 
-The finished board is a 3D part for the case and a milling job for the CNC. On the Genmitsu a job is one G-code file per board side, because its controller changes tools mid-job. Larger designs are pointed to KiCad.
+The finished board is a 3D part for the case and a milling job for the CNC. A job is one G-code file per board side on a machine that can change tools during a job, and one file per tool on one that cannot. Larger designs are pointed to KiCad.
--- a/usecases/UC-4.md
+++ b/usecases/UC-4.md
@@ -8,2 +8,2 @@
 Goal: a milling job that matches the board.
-Outcome: a job with one file per side on the Genmitsu, tied to the board's current state.
+Outcome: a job with one file per side where the machine can change tools during a job, tied to the board's current state.
```
