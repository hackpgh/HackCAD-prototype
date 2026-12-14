---
id: R-CAM-038.CR-1
target: R-CAM-038
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: ec21a4434406
to: 044bb8d8f7fd
---

## Clauses

@ C2 edit
~ A-CAM-1 MUST choose the machine that the space library marks for circuit [-boards (the Genmitsu at HackPGH).-]{+boards.+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** the double-sided board on a Ready test profile with a bitsetter, and on the shipped Genmitsu profile.
+**Given** the double-sided board on a Ready test profile with a bitsetter, and on a profile without travel.
 
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The toolpath engine must make a complete job from a board with one action: the space's board-milling machine, copper-clad stock of the board's thickness with a margin of at least 12.35 mm if pins are needed, the zero, and the operations of the board sequence.
-- The toolpath engine must choose the machine that the space library marks for circuit boards (the Genmitsu at HackPGH), and must ask when there is none or more than one.
+- The toolpath engine must choose the machine that the space library marks for circuit boards, and must ask when there is none or more than one.
 - The toolpath engine must make the affected operations again when traces, holes, the outline or the board's rules change, keeping the member's changes to bits, feeds, passes and tabs.
@@ -9,3 +9,3 @@
 
-**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. SRC-31 replaces the file per bit of SRC-21#p14 for the Genmitsu. Until the Genmitsu's profile is complete, the job can be planned and simulated, but not posted.
+**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. One file per side (SRC-16#p26) replaces the file per bit of SRC-21#p14 on machines that can change bits during a job. On a machine whose profile is incomplete, the job can be planned and simulated, but not posted. No machine is marked for boards until the space marks one, so HackCAD asks.
 
```
