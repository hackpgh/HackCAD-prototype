---
id: F-WOOD-7.CR-1
target: F-WOOD-7
kind: clarification
version: 0.12.4
date: 2026-12-30
issue: "#402"
summary: "#402 audit: the plan set is the chosen sheets, with one page for each distinct cut part, as built"
from: 4d4b70d2c861
to: d636acebb68f
---

## Clauses

@ AC4 replace
- The coffee table's plan set has four sheets, overall, exploded, leg and joinery, in one file (UC-3) (SRC-26#p18, step 17).
+ With the sheets overall, exploded, leg and joinery chosen, the coffee table's plan set is one file of those four sheets (UC-3) (SRC-26#p18, step 17).
@ AC5 edit
~ [-Every-]{+In an inch project, each distinct+} part that is cut from stock has its own page with {+its quantity and +}fractional dimensions to 1/32 in (UC-3) (WW-5).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**Change.** All of it comes from the model. The cut list groups parts by stock, with grain and quantity. The lumber order goes back to rough sizes and adds waste for the lumber's grade. The sheet layout shows how the parts fit on real 4 × 8 sheets, saw cuts included. Plans print as a set: the whole thing, the exploded view, a page per part and the joints. Nothing is stored as a list, so nothing goes out of date.
+**Change.** All of it comes from the model. The cut list groups parts by stock, with grain and quantity. The lumber order goes back to rough sizes and adds waste for the lumber's grade. The sheet layout shows how the parts fit on real 4 × 8 sheets, saw cuts included. Plans print as a set: the whole thing, the exploded view, a page for each distinct part and the joints. Nothing is stored as a list, so nothing goes out of date.
```
