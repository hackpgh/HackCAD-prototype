---
id: R-SKT-041.CR-1
target: R-SKT-041
kind: revision
version: pending
date: 2026-12-24
issue: "#62"
summary: "as built (#62): the References section, dragging a card onto the canvas, refused and lost references"
from: 4dafe4eedee7
to: 030cc6f03ad0
---

## Clauses

@ meta.design
- [SCR-SKETCH-01, UXR-SKETCH-001.C1, UXR-SKETCH-001.C2]
+ [SCR-SKETCH-01, SCR-SKETCH-02.E9, SCR-SKETCH-02.S7, SCR-SKETCH-02.I5, SCR-SKETCH-02.I6, UXR-SKETCH-001.C1, UXR-SKETCH-001.C2]
@ C11 insert after C10
+ A-EVAL-1 MUST keep the geometry of a reference where it last was when its source sketch is gone, and mark the reference as lost.
@ C12 insert after C11
+ A-UI-1 MUST list the references of the open sketch by name, hidden ones too, each with what C6, C7 and C8 offer.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The source is deleted
+verifies: [C11]
+---
+
+Framework: GoogleTest.
+
+**Given** a sketch that shows another one as a reference.
+
+**When** the sketch is written and read again, the source sketch is deleted, and that is undone.
+
+**Then** what is read is what was written; after the deletion the reference is marked as lost and its geometry is where it was; after the undo it is no longer lost.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: The list of references
+verifies: [C12]
+---
+
+Framework: Qt Test.
+
+**Given** a sketch that shows "Case openings" as a reference.
+
+**When** it is hidden and shown again from the list, and then removed from its menu.
+
+**Then** the list names it, also while it is hidden and nothing of it is drawn, and is gone after the removal.
--- a/prose.md
+++ b/prose.md
@@ -5,2 +5,10 @@
 Copy into sketch turns it, or just the selected lines, into ordinary lines. It can also be hidden, which changes nothing else, or removed, in which case the lines that depended on it stay where they are and are free again. A reference that would depend on itself is refused with the reason.
+
+**As built.** The open sketch keeps a copy of the reference's geometry under IDs of its own, and every rebuild brings that copy in line with the source before the sketch is solved. That is why rules on it survive, and why a reference whose source is deleted keeps its lines: it is marked "source lost" and follows again if the source comes back.
+
+- The reference turns and mirrors about the centre of its own outline. A move is a shift from where the source lies, so a moved reference still follows its source.
+- Where the two sketches are not parallel, a circle is seen as an ellipse, an arc as a spline through 17 points, and what is seen edge-on as a line.
+- Move is done with the pointer. There are no number fields for it; a dimension from the reference to a shape places the shape, not the reference.
+- Copy into sketch turns the lines into ordinary ones in place. They keep their IDs and rules and are locked where they are, until the lock is removed.
+- A placed copy of a sketch leaves the source's references out.
 
@@ -15 +23,3 @@
 - TC-5 (GoogleTest): No loops.
+- TC-6 (GoogleTest): The source is deleted.
+- TC-7 (Qt Test): The list of references.
```
