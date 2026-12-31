---
id: SCR-WOOD-08.CR-5
target: SCR-WOOD-08
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
pins: [definition@0.12.4]
from: b10477c7ed0b
to: 44359688b575
---

## Clauses

@ S4 edit
~ state out of date: a part,{+ how often it is placed,+} the kerf or the grain setting changed after the layout was made → "Out of date: the parts or settings changed · Optimise" in amber above the old layout, which is drawn paler; it stays until Optimise or until the tab is opened again
@ S6 edit
~ state not in the list: parts with a stock that are made in another way, [-or -]a part that cannot be [-computed-]{+computed, or a drawn part that is not placed in Assembly while others are+} → a line below the list, "Made another way, not listed: ‹names›" [-or -]"Cannot be computed, not listed: ‹names›"{+ or "Not placed in Assembly, not listed: ‹names›"; on the other two tabs "Not placed in Assembly, not counted: ‹names›"+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-The panel lies below the view instead of in a window of its own, so that a member sees the part that belongs to a row while the list is open. The lists are read from the model each time; only the waste, the kerf and the grain setting are kept in the project.
+The panel lies below the view instead of in a window of its own, so that a member sees the part that belongs to a row while the list is open. The lists are read from the model each time, and count each part as often as it is placed in Assembly; only the waste, the kerf and the grain setting are kept in the project.
 
```
