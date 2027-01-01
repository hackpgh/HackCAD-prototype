---
id: R-SKT-043.CR-1
target: R-SKT-043
kind: correction
version: pending
date: 2026-12-31
issue: "#106"
summary: "As built (#106): a loop is named by the step it comes from; deleting a part turns links to its sketches into copies; an interface sketch lies on the face of the still part, and two copies of one part cannot have one"
from: 5086cd53f5c9
to: 48d918155c88
---

## Clauses

@ C4 edit
~ A-UI-1 MUST show a chain chip "Linked · ‹sketch› in ‹part›" [-on-]{+beside+} the [-instance,-]{+selected instance in the view, and a chain that says the same on hover+} in the tree and in the [-history,-]{+history;+} [-which-]{+a click on any of them+} goes to the [-source on a click.-]{+source.+}
@ C5 edit
~ A-UI-1 MUST open the source when an instance is double-clicked, with the banner "Changes affect N parts", where N counts the parts that hold a linked instance of [-it.-]{+it, also through an instance that is itself linked to.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Use here ▸ Linked places a sketch like a copy, but the lines stay those of the source. A chain chip names the source and leads to it. The instance itself cannot be edited, only moved, turned or mirrored.
+**Requirement.** Use here ▸ Linked places a sketch like a copy, but the lines stay those of the source. A chain chip names the source and leads to it. The instance itself cannot be edited, only moved, turned or mirrored, with Place again… in its menu.
 
```
