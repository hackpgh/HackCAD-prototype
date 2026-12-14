---
id: A-DOC-1.CR-1
target: A-DOC-1
kind: revision
version: 0.3.4
date: 2026-12-14
issue: 3
summary: "as built (#3): snapshot of the current document, preview, and groups as one step"
from: c072f1b972e2
to: 5470b797d6ae
---

## Clauses

@ P2 edit
~ provides: `undo()` and `redo()` — step through the log, across sketch, model and settings [-changes-]{+changes; commands sent as one group are one step+}
@ P3 edit
~ provides: [-`snapshot(revision)`-]{+`snapshot()`+} — an immutable view of the document {+as it is now, +}for other components{+ and threads+}
@ P7 insert after P6
+ provides: `preview(command)` — what the document would be after a command, without a log entry or event

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-A command names its type and arguments, is checked, then applied as a whole or not at all. The log keeps each command with the change it made and the reverse of that change, so undo is exact and unlimited across sketch and model work. Commands that belong together (one drag, one dialog OK) form a single undo step.
+A command names its type and arguments, is checked, then applied as a whole or not at all. The log keeps each step with the document before and after it. Both share every part and feature that did not change, so undo is exact and unlimited across sketch and model work without copying the document. Commands that belong together (one drag, one dialog OK) carry the same `group` and form a single undo step.
 
```
