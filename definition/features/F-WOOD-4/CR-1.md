---
id: F-WOOD-4.CR-1
target: F-WOOD-4
kind: clarification
version: 0.12.3
date: 2026-12-27
issue: 371
summary: "definition audit (#371): cabinet panels, their list, drawer proportions, boards and refusals stated as built"
from: 824a5211d9c3
to: 149f880ae117
---

## Clauses

@ AC1 edit
~ A cabinet of 21 × 26 × 27 in gives [-five-]{+two+} [-panels-]{+sides, a top, a bottom and a back+} with [-dadoes-]{+exactly that outside size; the bottom sits in a dado and the top in a rabbet of the sides, and each groove is+} as wide as the [-plywood's -]real thickness{+ of the panel in it+} (UC-1) (SRC-23#p6, step 5).
@ AC2 replace
- Each of the five panels can be found and edited from one list, and is highlighted when pointed at (UC-1) (SRC-23#p6, step 5; UF-02).
+ The five panels are listed in the properties of every part of the cabinet, each with Edit joint and Edit panel, and the panel of the row under the pointer is highlighted (UC-1) (SRC-23#p6, step 5; UF-02).
@ AC3 edit
~ Three graduated drawers [-with the smallest on top -]fill the [-opening,-]{+opening with heights in the proportion 3, 4 and 5 from the top,+} and each box is exactly the opening less the {+slides' +}1/2 in gap on both [-sides-]{+sides; from 1 to 12 drawers can be asked for, and each brings one pair of slides as a bought part+} (UC-2) (SRC-23#p7, step 6).
@ AC4 edit
~ A 44 × 22 in top from boards [-about-]{+no wider than+} 5 1/2 in [-wide -]has four [-boards,-]{+boards of equal width, the fewest that will do, with every second board's growth rings turned over and+} each{+ board to be+} listed for cutting (UC-3) (SRC-26#p11, step 10).
@ AC5 edit
~ Changing the cabinet's width changes panels, drawers and fronts [-together-]{+together, and a change made to one panel is kept+} (UC-1, UC-2).
@ AC6 insert after AC5
+ A cabinet size that leaves no room inside is refused with the smallest size that works, and slides too long for the depth are refused with the longest slide that fits (UC-1, UC-2).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**Change.** The member gives a cabinet's outside size and gets five panels with their joints. A list shows every panel, with a way to edit each one or its joint. Click the opening for drawers: say how many, choose even or graduated heights and the slides, and the boxes come out the right width. Wide tops are made from boards with their rings alternating, and the app says why. Everything follows when a size changes.
+**Change.** The member gives a cabinet's outside size and gets five panels with their joints. The properties of the cabinet list every panel, with a way to edit each one or its joint. Add drawers, say how many, choose even or graduated heights and the slides, and the boxes come out the right width. Wide tops are made from boards with their rings alternating, and the app says why. Everything follows when a size changes.
```
