---
id: R-DRW-007.CR-1
target: R-DRW-007
kind: revision
version: pending
date: 2026-12-25
issue: "#69"
summary: "as built (#69): the two answers to the hint on hidden depths, what counts as a hidden depth, and that the chip of a section opens its panel"
from: 78055d26f664
to: d562cefdbabc
---

## Clauses

@ C1 edit
~ A-DRW-1 MUST find a hidden depth when a pocket or blind hole of the drawn part has its floor visible in no view as a solid edge seen from the side, and no section passes through [-it.-]{+it; a detail does not count as a view, and parts from the library are left out.+}
@ C2 edit
~ A-UI-1 MUST show one suggestion per sheet, "This part has hidden [-depths-]{+depths",+} [-·-]{+with+} [-Add-]{+the button "Add+} a section", [-with a button that-]{+which+} starts Section with a line through the largest such [-feature.-]{+feature, and the button "Not on this sheet", which dismisses it.+}
@ C3 edit
~ A-UI-1 MUST NOT show the suggestion again on a sheet after the member dismisses [-it.-]{+it, also when the project is opened again.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** If a part has a pocket or a blind hole whose depth cannot be seen in any view, the hint bar says "This part has hidden depths · Add a section". The button starts a section through the largest such feature. The suggestion goes away when a section shows the depth, or when the member dismisses it; on that sheet it does not come back.
+**Requirement.** If a part has a pocket or a blind hole whose depth cannot be seen in any view, the hint bar says "This part has hidden depths" with the buttons "Add a section" and "Not on this sheet". The first starts a section through the largest such feature. The suggestion goes away when a section shows the depth, or when the member clicks the second; on that sheet it does not come back.
 
```
