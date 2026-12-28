---
id: R-WOOD-019.CR-1
target: R-WOOD-019
kind: correction
version: pending
date: 2026-12-28
issue: "#82"
summary: "as built (#82): the choice, the order and the paper are kept with the project when the plans are exported (C6); a part that cannot be computed gets no page and is named (new C8, TC-4); what counts as a curved edge, templates ticked at first"
from: 5b91f4764757
to: 56f70957bdfa
---

## Clauses

@ C1 edit
~ A-DRW-1 MUST make these sheets in this order: Overall with front, side and top views and the outer sizes; Exploded with numbered parts in build order; one per distinct cut part with its dimensions and quantity; Joinery details with one enlarged view per kind of [-joint;-]{+joint, when there are joints;+} Cut list; and Sheet layout when there are sheet parts.
@ C6 edit
~ A-DOC-1 MUST store the {+paper, the +}choice and{+ the+} order of the [-sheets,-]{+sheets with the project when the plans are exported, as one step of Undo,+} and A-DRW-1 redraws them from the model each time.
@ C8 insert after C7
+ A-DRW-1 MUST make no page of its own for a part that cannot be computed, and A-UI-1 names every such part in the window.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Parts that cannot be computed
+verifies: [C8]
+---
+
+GoogleTest.
+
+**Given** the bookshelf with a shelf made so short that its dado fails,
+**when** the plans are made,
+**then** the parts of that joint are named as not computed and have no page, and the other sheets are there.
--- a/prose.md
+++ b/prose.md
@@ -9,3 +9,5 @@
 
-Dimensions are fractions to 1/32 in. Parts with curves can have a full-size template, spread over pages. The member can leave sheets out or change their order, and the choice is remembered. The sheets are drawn from the model each time. If Test fit still has open reports, the window says so, but the plans can be exported.
+Dimensions are fractions to 1/32 in. Parts with curves can have a full-size template, spread over pages; it is ticked at first. The member can leave sheets out or change their order, and the choice is remembered. The sheets are drawn from the model each time. If Test fit still has open reports, the window says so, but the plans can be exported. A part with a failed step has no page and is not in the cut list; the window and the printed cut list name it.
+
+What is a curved edge: an arc or curve in the outline of the part, seen on its broad side, or on a narrow side when it is longer than twice the thickness. Holes, pockets and small rounded corners are none. Bought and reference bodies have no page, no template and no line in the cut list; they can be seen in the overall and the exploded sheet. Sizes that find no room beside a part are counted in a line on its sheet.
 
@@ -13,2 +15,2 @@
 
-**Verification.** GoogleTest on the PDF's pages and texts; Qt Test for the window.
+**Verification.** GoogleTest on the pages and their texts; Qt Test for the window and for the PDF, which is read back and measured. No page was printed on paper.
```
