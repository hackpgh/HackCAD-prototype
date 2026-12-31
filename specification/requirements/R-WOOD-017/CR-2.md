---
id: R-WOOD-017.CR-2
target: R-WOOD-017
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
from: ea5f51112545
to: e38f8c61a916
---

## Clauses

@ C9 insert after C8
+ A-WOOD-1 MUST order for every part in its quantity in the cut list, and A-UI-1 names the drawn parts that are not placed while others are.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Buys what is placed
+verifies: [C9]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** parts from rough lumber, from ready boards and from a sheet, each placed several times, and one that is not placed.
+
+**When** the order is worked out.
+
+**Then** the board feet, lengths and sheets are those for all placings, and the part that is not placed is named and not bought.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Rough lumber is sold by the board foot: thickness × width × length in inches, divided by 144. The order takes the thickness as sold (4/4 is 1 in), the part's width, and its length plus 1 in for milling. Square blanks are counted as wide as the rough board is thick. Rough boards thinner than 1 in are counted as 1 in thick, as the trade does. Waste is then added by grade: 20 % for FAS, 30 % for #1 common, or any number the member prefers; it is one setting for the whole project. The total is rounded to the nearest board foot, at least 1. Wood thinner than 3/4 in is bought by the piece, 1 in larger on every side. Plywood is bought by the sheet, as the sheet layout counts them, and ready boards such as 2×4s by the number of lengths, usually 8 ft. For those no waste is added, and every part is taken from a board of its own width: narrow parts are not ripped side by side from one board. A part longer or wider than its stock is named.
+**Requirement.** Rough lumber is sold by the board foot: thickness × width × length in inches, divided by 144. The order takes the thickness as sold (4/4 is 1 in), the part's width, and its length plus 1 in for milling. Square blanks are counted as wide as the rough board is thick. Rough boards thinner than 1 in are counted as 1 in thick, as the trade does. Waste is then added by grade: 20 % for FAS, 30 % for #1 common, or any number the member prefers; it is one setting for the whole project. The total is rounded to the nearest board foot, at least 1. Wood thinner than 3/4 in is bought by the piece, 1 in larger on every side. Plywood is bought by the sheet, as the sheet layout counts them, and ready boards such as 2×4s by the number of lengths, usually 8 ft. For those no waste is added, and every part is taken from a board of its own width: narrow parts are not ripped side by side from one board. A part longer or wider than its stock is named. The order is for every part in its quantity in the cut list, so a part placed four times is bought four times; drawn parts that are not placed while others are count nothing and are named.
 
```
