---
id: R-SKT-044.CR-2
target: R-SKT-044
kind: correction
version: pending
date: 2026-12-31
issue: "#106"
summary: "As built (#106): the question before a shared sketch is deleted also comes when the sketch goes with its part or its joint"
from: cc80a75f1fb1
to: cff3f1dc5eb0
---

## Clauses

@ C5 edit
~ A-UI-1 MUST ask before a sketch with linked instances is deleted,{+ also when it goes with its part or, as an interface sketch, with its joint,+} naming the parts and their number, and offer Unlink all and delete, and Cancel.
@ C6 edit
~ A-DOC-1 MUST on Unlink all and delete turn every instance into an independent copy and delete the source, as one undo step; [-deleting -]the [-part-]{+same+} [-that-]{+MUST+} [-holds-]{+happen when+} the source [-MUST-]{+goes+} [-turn-]{+with+} [-them-]{+its+} [-into-]{+part+} [-copies-]{+or+} [-too.-]{+its joint.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Deleting a sketch that others link to asks first: "3 parts link to this sketch". Unlink all and delete turns each instance into an ordinary copy, so no part changes, and then removes the source. What the source's own part has built from the sketch goes with it, and the question names that too. One undo brings everything back.
+Deleting a sketch that others link to asks first: "3 parts link to this sketch". Unlink all and delete turns each instance into an ordinary copy, so no part changes, and then removes the source. What the source's own part has built from the sketch goes with it, and the question names that too. One undo brings everything back. The question also comes when the sketch goes together with something else: with its part, or, for an interface sketch, with its joint or one of the two parts of it in the assembly. Then it says, for example, "3 parts link to a sketch that is deleted with Plate", and names the sketch.
 
```
