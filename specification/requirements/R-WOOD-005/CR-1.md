---
id: R-WOOD-005.CR-1
target: R-WOOD-005
kind: revision
version: pending
date: 2026-12-26
issue: "#76"
summary: "as built (#76): joinery"
from: b915f81deb99
to: a9640c9fa170
---

## Clauses

@ C2 edit
~ A-EVAL-1 MUST cut for a dado a groove in the first part as wide as the second part's real thickness plus the fit gap, 1/4 in deep by [-default,-]{+default or less where the first part is too thin for it,+} and lengthen the second part by that depth into the groove.
@ C5 edit
~ A-EVAL-1 MUST use a fit gap of 0 in by default and accept 0 to 1/16 in, shared equally by both sides of [-the-]{+a dado's+} groove [-or-]{+and+} [-finger.-]{+of a finger, and left whole at the one wall of a rabbet.+}
@ C8 insert after C7
+ A-EVAL-1 MUST refuse a second joint between two parts that a joint joins already, and give the reason.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-All these sizes can be changed. A fit gap from 0 to 1/16 in can be added for a looser joint; it starts at 0. When the stock or a part changes, the joint is worked out again. Parts must meet (within 1/64 in), and at least 1/16 in of wood must remain below a groove.
+All these sizes can be changed. A fit gap from 0 to 1/16 in can be added for a looser joint; it starts at 0. When the stock or a part changes, the joint is worked out again. Parts must meet (within 1/64 in), and at least 1/16 in of wood must remain below a groove. Two parts have one joint between them.
 
@@ -10,2 +10,4 @@
 
+**As built (#76).** The step is `joint` (M-FEAT-1): it names both parts, the first with the groove, and the kind. It is worked out from both parts as they were before it, so neither half waits for the other. The parts may lie in different parts of the project; the step then stands in the later one. Sizes that follow from a thickness are not kept, so a stock that is measured again changes the joint. A dado in a thin part starts shallower than 1/4 in; a depth that was typed is refused instead. At a box joint the first part keeps the outer fingers and the slots are half the gap wider on each side. The view `joint_preview` gives the wood that is added and cut before the joint is made.
+
 **Verification.** GoogleTest on volumes and contact.
```
