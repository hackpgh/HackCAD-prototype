---
id: R-PRT-008.CR-1
target: R-PRT-008
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
from: ba72dca014f3
to: 422dd70c9799
---

## Clauses

@ C10 edit
~ A-DOC-1 MUST store the plates, mark them out of date when a packed body {+or its quantity +}changes,{+ also by a placing in Assembly,+} and treat packing as one undoable step.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Copies follow the assembly
+verifies: [C1, C10]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** plates packed with a printed part.
+
+**When** the part is placed more often in Assembly.
+
+**Then** the plates are out of date, and packing again puts one copy on the plates for each placing.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Pack places every copy of every printed body on as many plates as needed. Bodies stay 5 mm apart and 5 mm from the edge of the bed; a body that only fits without that edge may use it. Larger bodies go first, and a new plate starts only when a body fits none of the plates already begun. Bodies are turned about the vertical but never tipped: they keep the chosen side down, or the recommended one if none was chosen. Plates are kept to one material; on a printer with one slot, also to one colour. With variants, the quantities of the variant table are used. A body that is too big is left off and listed with the reason. Packing the same parts twice gives the same plates. If a part changes later, the plates are shown as out of date until packed again. A hundred bodies take at most 5 seconds.
+**Requirement.** Pack places every copy of every printed body on as many plates as needed. Bodies stay 5 mm apart and 5 mm from the edge of the bed; a body that only fits without that edge may use it. Larger bodies go first, and a new plate starts only when a body fits none of the plates already begun. Bodies are turned about the vertical but never tipped: they keep the chosen side down, or the recommended one if none was chosen. Plates are kept to one material; on a printer with one slot, also to one colour. With variants, the quantities of the variant table are used. A body that is too big is left off and listed with the reason. Packing the same parts twice gives the same plates. If a part changes later, or is placed once more in Assembly, the plates are shown as out of date until packed again. A hundred bodies take at most 5 seconds.
 
```
