---
id: R-WOOD-017.CR-1
target: R-WOOD-017
kind: correction
version: pending
date: 2026-12-27
issue: "#81"
summary: "as built (#81): rough boards thinner than 1 in are counted as 1 in, as the trade does; one waste for the project; ready boards without waste, one part to a width; parts larger than their stock are named"
from: a573843f19ea
to: ea5f51112545
---

## Clauses

@ C1 edit
~ A-WOOD-1 MUST compute board feet as rough thickness × width × length in inches, divided by [-144.-]{+144, and count rough lumber thinner than 1 in as 1 in.+}
@ C3 edit
~ A-WOOD-1 MUST add waste as a percentage: 20 % for FAS, 30 % for #1 common, or a number from 0 to 100 that the member types; FAS is the [-default.-]{+default, and one number counts for all rough lumber of the project.+}
@ C6 edit
~ A-WOOD-1 MUST order sheets by the count from the sheet layout, and ready boards by the number of lengths needed to cut the parts with the saw's kerf between [-them.-]{+them, one part to a board's width and no waste added.+}
@ C8 insert after C7
+ A-UI-1 MUST name in the order each part that is larger than its stock.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: Larger than its stock
+verifies: [C8]
+---
+
+GoogleTest.
+
+**Given** a rail and a beam 200 in long, both of walnut 4/4 that is sold 96 in long,
+**when** the order is made,
+**then** the line of walnut names the beam and not the rail.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,6 @@
-**Requirement.** Rough lumber is sold by the board foot: thickness × width × length in inches, divided by 144. The order takes the thickness as sold (4/4 is 1 in), the part's width, and its length plus 1 in for milling. Square blanks are counted as wide as the rough board is thick. Waste is then added by grade: 20 % for FAS, 30 % for #1 common, or any number the member prefers. The total is rounded to the nearest board foot, at least 1. Wood thinner than 3/4 in is bought by the piece, 1 in larger on every side. Plywood is bought by the sheet, as the sheet layout counts them, and ready boards such as 2×4s by the number of 8 ft lengths.
+**Requirement.** Rough lumber is sold by the board foot: thickness × width × length in inches, divided by 144. The order takes the thickness as sold (4/4 is 1 in), the part's width, and its length plus 1 in for milling. Square blanks are counted as wide as the rough board is thick. Rough boards thinner than 1 in are counted as 1 in thick, as the trade does. Waste is then added by grade: 20 % for FAS, 30 % for #1 common, or any number the member prefers; it is one setting for the whole project. The total is rounded to the nearest board foot, at least 1. Wood thinner than 3/4 in is bought by the piece, 1 in larger on every side. Plywood is bought by the sheet, as the sheet layout counts them, and ready boards such as 2×4s by the number of lengths, usually 8 ft. For those no waste is added, and every part is taken from a board of its own width: narrow parts are not ripped side by side from one board. A part longer or wider than its stock is named.
 
-**Rationale.** With these rules the coffee table of SRC-26#p17 comes out as the tutorial says: walnut 10.15 bd ft, with 20 % waste 12.18, so 12; maple 4.81, with waste 5.78, so 6; and one piece of 8 × 8 in for the 6 in inlay. FAS at 20 % is from the source; 30 % for #1 common, the rounding and the by-the-piece limit are assumed.
+**Rationale.** With these rules the coffee table of SRC-26#p17 comes out as the tutorial says: walnut 10.15 bd ft, with 20 % waste 12.18, so 12; maple 4.81, with waste 5.78, so 6; and one piece of 8 × 8 in for the 6 in inlay. FAS at 20 % is from the source; 30 % for #1 common, the rounding and the by-the-piece limit are assumed. No published rule gives a waste factor for a grade: the grades of the National Hardwood Lumber Association (NHLA) say how much of a board is clear (83 1/3 % for FAS, 66 2/3 % for #1 common), not how much a project loses.
+
+**As built (#81).** The board foot and the rule for thin boards are from the *Rules for the Measurement and Inspection of Hardwood and Cypress* of the NHLA (2023, rule 16: lumber thinner than 1 in is measured as 1 in), checked on 2026-12-27. Softwood is sold by its nominal sizes (American Softwood Lumber Standard PS 20-20, 2.2). The order is worked out by the view `lumber_order`; the waste is kept in the project and changed with `set_cut_list`.
 
```
