---
id: R-SKT-024.CR-1
target: R-SKT-024
kind: revision
version: 0.10.8
date: 2026-12-16
issue: "#19"
summary: "as built (#19): the conflict card; several rules go together where no single one settles a clash, the other ways are in a menu of their own button, and the wording of the sentences and notes"
from: 931ba74f7223
to: 75a912d43a23
---

## Clauses

@ C2 edit
~ A-DOC-1 MUST on Keep new remove one constraint of the clashing [-set-]{+set, or the fewest found where no single one settles the clash,+} and add the new one, and name [-the-]{+each+} one it removes on the button.{+ Constraints that are one row of the list MUST go together.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- **Keep new** adds the new value and removes one clashing rule, which is named: "Keep 50 · removes: right half is 30". The most recent rule is proposed, and another can be picked.
+- **Keep new** adds the new value and removes one clashing rule, which is named: "Keep 50 · removes: right half is 30". The most recent rule is proposed, and another can be picked. Where no single rule makes room, the button names each one that goes.
 - **Keep old** drops the new value, or puts the former one back.
```
