---
id: R-HIST-014.CR-1
target: R-HIST-014
kind: correction
version: 0.14.11
date: 2026-12-18
issue: "#34"
summary: "as built (#34): a Used by chip finishes the sketch, opens the step's panel and opens the sketch again when it closes (R-HIST-014 C2, SCR-MODEL-04 E5); no Fix on a red chip yet; a step no tool's panel can show is selected and shown (SCR-MODEL-02 I3); the model changes at OK or Back to latest"
from: ecdf0de58e70
to: 7e5c068e4909
---

## Clauses

@ C2 edit
~ A-UI-1 MUST open the panel of a step when its chip is clicked, [-keep-]{+finishing+} the sketch [-open behind it,-]{+first,+} and [-return to-]{+open+} the sketch{+ again+} when the panel closes.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** When a sketch that already made something is opened, a strip under the toolbar shows the steps built on it, directly or through other steps, in build order: "Extrude 1 › Fillet 2 › Shell 1". A click on a chip opens that step's panel while the sketch stays open behind it; closing the panel returns to the sketch. If the sketch change makes a step impossible, its chip turns red with a one-line reason such as "wall thicker than the part" and offers Fix. The steps after it turn grey. The sketch change itself is always accepted. A spinner shows which steps are being rebuilt. If there are too many chips, the strip ends in "+3", which opens the full list.
+
+**As built (#34).** A chip finishes the sketch before it opens the step's panel, since one tool works at a time, and opens the sketch again when the panel closes with OK or Cancel; the change made in the panel is its own undo step. A red chip gives its reason beside the chips and in its tooltip, without Fix yet (SCR-MODEL-04 I4). Shell does not exist yet, so the tests use a Pattern and a pocket where the test cases name Shell 1.
 
```
