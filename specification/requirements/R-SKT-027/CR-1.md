---
id: R-SKT-027.CR-1
target: R-SKT-027
kind: correction
version: 0.10.9
date: 2026-12-16
issue: "#20"
summary: "as built (#20): projected edges, their links and what happens when a source is lost"
from: 0583f088ceb6
to: 17e414ec2384
---

## Clauses

@ C6 insert after C5
+ A-DOC-1 MUST treat a source edge that was divided, or whose projection is of another kind now, as one that cannot be found.
@ C7 insert after C6
+ A-DOC-1 MUST link the projected geometry again when its source edge can be found again.
@ C8 insert after C7
+ A-DOC-1 MUST keep the drawn geometry and all rules when the rules cannot follow a source that moved, and give the sketch the state `conflict` until they can.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Renumbered, divided, of another kind, and back
+verifies: [C1, C6, C7]
+---
+
+Framework: GoogleTest. In `projection.edges_that_are_renumbered_divided_or_of_another_form` and `projection.keeps_what_lost_its_source`.
+
+**Given** a projected edge of a box.
+
+**When** the edges of the box get other numbers, the edge is divided in two, is whole again, and is then seen from its end.
+
+**Then** the line follows the renumbered edge, is `source lost` in place while the edge is divided, follows again when it is whole, and is lost again when only a point of it is seen.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Rules that cannot follow
+verifies: [C8]
+---
+
+Framework: GoogleTest. In `projection.rules_that_cannot_follow_stay`.
+
+**Given** a line of fixed length tied to two projected edges that are 40 apart.
+
+**When** the part becomes 90 wide, and then 40 again.
+
+**Then** at 90 the drawn line has not moved, no rule is gone and the sketch is in conflict; at 40 every rule holds again.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,6 @@
 There are two repairs. Pick a new source links it to another edge, and keeps the rules on it when the new edge is of the same kind. Break link makes it an ordinary line, locked where it is.
+
+HackCAD never guesses. An edge that was divided in two, or that is a circle now and was a line, counts as lost. When the source is back, by an undo or another size, the link is whole again by itself.
+
+A source can also move further than the rules allow, as when a line of fixed length is tied to two edges that move apart. Then the drawn shapes stay where they are, no rule goes, and the sketch is shown as one whose rules disagree.
 
@@ -11 +15,3 @@
 - TC-3 (GoogleTest): Break the link.
+- TC-4 (GoogleTest): Renumbered, divided, of another kind, and back.
+- TC-5 (GoogleTest): Rules that cannot follow.
```
