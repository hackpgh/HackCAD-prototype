---
id: R-HIST-006.CR-2
target: R-HIST-006
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 825758961dc5
to: ba670be2cb4e
---

## Clauses

@ meta.source
- [F-HIST-2.AC3, F-HIST-2.AC4, F-HIST-2.AC5, F-HIST-2.AC7]
+ [F-HIST-2.AC3, F-HIST-2.AC4, F-HIST-2.AC5, F-HIST-2.AC7, F-HIST-2.AC8]
@ C12 insert after C11
+ A-DOC-1 MUST offer, for a projected shape that has lost its edge, a command that ends the following and keeps the shape as it is, and the whole of it MUST be one undo step.
@ C13 insert after C12
+ A-UI-1 MUST show, for a likely or lost reference, the old place and every candidate with how alike it is in per cent, change nothing until the member accepts one, picks another part or keeps the shape, and make each of these one undo step; two candidates about equally alike are shown as lost, with both as candidates.

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: The card shows the candidates and changes nothing
+verifies: [C12, C13]
+---
+
+Qt Test `ViewportRepairTest::aGuessIsAccepted`, `aShapeKeepsItsForm`, `theViewShowsWhereItWas`, `aCandidateIsOutlined` and `theKeysAreEnough`; GoogleTest `resolver.does_not_choose_between_two_that_are_alike`, `repair.a_guess_waits_for_somebody` and `repair.a_projected_edge_is_followed_again`.
+
+**Given** a projected edge whose source has been redrawn so that it is likely, one that has two equally alike parts, and a projected shape that has lost its edge.
+
+**When** the card is opened, a candidate is accepted, another part is picked, and Keep its shape is chosen, each followed by undo.
+
+**Then** the card shows the old place with a cross and the candidates with their per cent while the document is the same as before it was opened; two about equally alike parts are lost and both are shown; each of the three choices is one undo step that restores the state before it exactly; the shape that was kept stays as it is and follows no edge.
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
+**As built** (#28). The card DLG-MODEL-01 is a card at the lower left of the 3D view, opened by Fix in the strip above the view, by the count in the status bar or by the command search. It has Use this one (or Looks right), Pick another, Keep its shape for a projected shape, Edit and Suppress, which are disabled with the reason while no panel or no switch exists, and Undo. All of it works with the keyboard. Not built yet: C1 and C4 for modelling steps, which have no references in a document before #40; C5 does not check that a picked part exists before the step; C7, since no command of the window deletes a step (#32); C9 shows the whole model while picking, not the part before the step (#32).
+
 **Rationale.** The sources ask for a repair that re-picks a lost reference with the closest match highlighted (SRC-16#p14, SRC-15#p61) and for a sketch that is flagged, not deleted, when its face disappears (SRC-15#p45). Keeping the sketch usable on its last plane follows from that and is marked, never silent.
@@ -9 +11,2 @@
 **Verification.** A part is broken on purpose and repaired in each way; the file is saved and reopened in the broken state.
+- TC-7 (Qt Test): The card shows the candidates and changes nothing.
```
