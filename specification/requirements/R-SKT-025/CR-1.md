---
id: R-SKT-025.CR-1
target: R-SKT-025
kind: revision
version: 0.10.8
date: 2026-12-16
issue: "#19"
summary: "as built (#19): the conflict card; several rules go together where no single one settles a clash, the other ways are in a menu of their own button, and the wording of the sentences and notes"
from: 37ab17b91504
to: a958410a8f5d
---

## Clauses

@ C3 edit
~ A-UI-1 MUST show a note in the hint bar for at least 4 seconds that names the rule, such as [-"Already-]{+"Line+} [-horizontal,-]{+1 is horizontal already,+} so this rule wasn't added".

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-**Then** the constraint count and the undo stack are unchanged, and the hint bar shows "Already horizontal, so this rule wasn't added" for at least 4 seconds.
+**Then** the constraint count and the undo stack are unchanged, and the hint bar shows "Line 1 is horizontal already, so this rule wasn't added" for at least 4 seconds.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A rule that is already true because of the others, such as a second horizontal rule on a level line, is not added. A note in the hint bar says so for at least 4 seconds (an assumed time): "Already horizontal, so this rule wasn't added". There is nothing to undo, because nothing changed.
+**Requirement.** A rule that is already true because of the others, such as a second horizontal rule on a level line, is not added. A note in the hint bar says so for at least 4 seconds (an assumed time): "Line 1 is horizontal already, so this rule wasn't added". There is nothing to undo, because nothing changed.
 
```
