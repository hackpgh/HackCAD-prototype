---
id: DLG-LIB-04.CR-4
target: DLG-LIB-04
kind: revision
version: pending
date: 2026-12-25
issue: 341
summary: approval for the space library is off until a space turns it on, in Settings (#341, SRC-45)
pins: [definition@0.11.2]
from: 030534fdd702
to: 38ea0d8dbe3b
---

## Clauses

@ E4 edit
~ [-Ask for approval, -]Reason, Return with reason, Approve | for the admin | the reason is required when returning; [-Ask-]{+whether the space asks+} for approval [-switches-]{+is+} [-the-]{+set+} [-space's-]{+in+} [-setting.-]{+DLG-SHELL-03.+}
@ I1 edit
~ entry: the badge on the Space chip in SCR-LIB-01, {+there only while a part waits +}for the admin [-and-]{+or a suggestion+} for [-an-]{+its+} [-owner with open suggestions.-]{+owner.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -58,3 +58,3 @@
     Divider()
-    HStack(spacing: 8) { HStack(spacing: 8) { CheckBox("Ask for approval", checked: true); Spacer(); Label("Reason:"); LineEdit("").frame(width: 300); PushButton("Return with reason").disabled(); PushButton("Approve", default: true) }.id("E4"); Callout(4) }
+    HStack(spacing: 8) { HStack(spacing: 8) { Spacer(); Label("Reason:"); LineEdit("").frame(width: 300); PushButton("Return with reason").disabled(); PushButton("Approve", default: true) }.id("E4"); Callout(4) }
   }
```
