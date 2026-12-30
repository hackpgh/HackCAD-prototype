---
id: R-ASM-006.CR-2
target: R-ASM-006
kind: correction
version: 0.21.4
date: 2026-12-30
issue: 402
summary: "audit (#402): suggestions cover shafts, holes are cut for footprints and mounts, every suggestion is a fixed joint"
from: 7d6c61233dfd
to: f3e13c0e195b
---

## Clauses

@ C1 edit
~ A-ASM-1 MUST [-look-]{+look,+} [-for matches between the connectors of-]{+when+} a library part{+ is+} dropped on a placed [-part-]{+part, for matches between its connectors+} (shaft axes, hole patterns, faces) and{+ the shaft under the pointer, or+} the flat face under the pointer with the holes of which the rim is within 20 px of it.
@ C5 edit
~ A-ASM-1 MUST cut missing holes into the host only on [-acceptance and-]{+acceptance,+} only [-in-]{+for+} [-Footprint-]{+a+} [-mode,-]{+part inserted as a footprint or with its mount, never into a library part or a component of a circuit board,+} in the same undo step as the joint.
@ C9 insert after C8
+ A-ASM-1 MUST join every accepted suggestion with a fixed joint.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: A suggestion is a fixed joint
+verifies: [C9]
+---
+
+**Runner.** GoogleTest (core), tests/core/library/offers_test.cpp.
+
+**Given** a NEMA 17 and a bracket with a bore.
+
+**When** a suggestion is accepted.
+
+**Then** the joint made is of type fixed and is not marked as added automatically.
--- a/prose.md
+++ b/prose.md
@@ -5,3 +5,3 @@
 - The app window must preview the first suggestion, accept it with Enter, go to the next with Tab, and leave the part where it is with Escape.
-- The assembly solver must cut missing holes into the host only on acceptance and only in Footprint mode, in the same undo step as the joint.
+- The assembly solver must cut missing holes into the host only on acceptance and only for a part inserted as a footprint or with its mount, never into a library part or a component of a circuit board, in the same undo step as the joint.
 - The assembly solver must add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be loose. It looks for them while Assembly is shown, and leaves out references, hidden parts, parts that share volume and parts whose automatic joint was deleted. It must remove the automatic joint when the member adds one of their own for the part that it holds, or moves that part.
```
