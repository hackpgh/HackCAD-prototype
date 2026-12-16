---
id: R-HIST-005.CR-1
target: R-HIST-005
kind: revision
version: 0.10.14
date: 2026-12-16
issue: "#28"
summary: "as built (#28): names, references, their repair and the corpus as they are made; the dialog shows one missing item at a time"
from: 51f3a2a43434
to: 264a23e551cf
---

## Clauses

@ C1 edit
~ A-NAME-1 MUST store each reference as its kind (face, edge or corner), its name, the part it belongs to, and a fingerprint: geometry type, centre, direction, size, neighbour [-names and-]{+names,+} the diagonal of the body's bounding [-box.-]{+box, and how many elements had the name.+}
@ C3 edit
~ A-NAME-1 MUST return found when the name belongs to exactly one element and is not [-weak.-]{+weak, unless several had it when the fingerprint was made and this one has other neighbours than the one that was chosen.+}
@ C4 edit
~ When the name belongs to several pieces, A-NAME-1 MUST return found with all pieces for an input that takes several elements, and found for an input that needs only a plane when all pieces lie in one [-plane.-]{+plane; when the reference meant one piece and exactly one has the neighbours of the fingerprint, it MUST return that one.+}
@ C14 insert after C13
+ A-NAME-1 MUST return lost, without candidates, when the name is not found and no fingerprint is stored.
@ C15 insert after C14
+ A step that keeps its own last state, as a sketch its plane or a projected shape its form, MUST NOT move to a likely match before a person accepts it.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `resolver.finds_after_a_size_change`.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `resolver.takes_all_pieces_of_a_divided_edge_and_face`.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `resolver.guesses_a_line_that_was_drawn_again`.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `resolver.does_not_guess_what_moved_too_far` and `resolver.does_not_choose_between_two_that_are_alike`.
 
--- a/TC-5.md
+++ b/TC-5.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `resolver.says_when_the_maker_is_suppressed`.
 
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-**Found.** Exactly one element has the stored name. If a cut has divided the element, a step that takes several edges or faces, such as a fillet, uses all the pieces, and a sketch that only needs a plane uses the common plane of the pieces. The member sees nothing.
+**Found.** Exactly one element has the stored name. If a cut has divided the element, a step that takes several edges or faces, such as a fillet, uses all the pieces, and a sketch that only needs a plane uses the common plane of the pieces. The member sees nothing. When someone chose one of several pieces, the piece with the same neighbours is taken. If only another piece is left, it has the right name and is still the wrong one, so it is compared like a new one.
 
@@ -13,3 +13,3 @@
 
-The best element is used if it scores at least 0.80 and is at least 0.10 ahead of the next. The step is then built and marked "check".
+The best element is used if it scores at least 0.80 and is at least 0.10 ahead of the next. The step is then built and marked "check". A sketch does not move to the guess: it can stay where it was, so it does until a person accepts the match, and so does a shape that follows an edge.
 
@@ -17,3 +17,3 @@
 
-A guess is never written into the stored reference. It is made again on every rebuild from the last certain description, so guesses cannot build on guesses and drift away. If the original element returns, for example after an undo, the reference is found again and the mark disappears. The weights and limits are assumed; they are constants in one place and are tuned against the corpus (R-HIST-007).
+A guess is never written into the stored reference. It is made again on every rebuild from the last certain description, so guesses cannot build on guesses and drift away. If the original element returns, for example after an undo, the reference is found again and the mark disappears. Files from before fingerprints hold only names; the fingerprints are added while the names are found, and without one there is nothing to compare. The weights and limits are assumed; they are constants in one place and are tuned against the corpus (R-HIST-007).
 
```
