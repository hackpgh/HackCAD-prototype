---
id: R-MOT-007.CR-1
target: R-MOT-007
kind: revision
version: pending
date: 2026-12-30
issue: "#110"
summary: "As built: the belt drive with its slot and stock loop, the motor at a rail end and the belt of a link (#110)"
from: 63ca2cbd363a
to: 2e628e9f87b0
---

## Clauses

@ C1 edit
~ A-MOT-1 MUST offer the snap when a motor is [-dragged-]{+put down+} within 20 px of the end of an extrusion or rail.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The motion engine must offer the snap when a motor is dragged within 20 px of the end of an extrusion or rail.
+- The motion engine must offer the snap when a motor is put down within 20 px of the end of an extrusion or rail.
 - The motion engine must offer Belt side Front and Back, and place the shaft upright beside the rail's end on that side.
@@ -8,3 +8,3 @@
 
-**Rationale.** Members cannot know X -32 and Y 64 before the plate exists (UF-14, SRC-27#p26). The 2 mm and the 20 px are assumed.
+**Rationale.** Members cannot know X -32 and Y 64 before the plate exists (UF-14, SRC-27#p26). The 2 mm and the 20 px are assumed. The offer comes when the motor is released and not while it is dragged. Back is the same side of the rail at both of its ends. Another offset later is set by snapping the motor again.
 
```
