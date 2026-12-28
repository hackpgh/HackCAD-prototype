---
id: R-MACH-001.CR-1
target: R-MACH-001
kind: correction
version: pending
date: 2026-12-28
issue: "#84"
summary: "as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood"
from: fac1b9bcdde3
to: e7f8178b340a
---

## Clauses

@ meta.constrained_by
- [A-LIB-1, A-EVAL-1, A-DOC-1, M-STOCK-1]
+ [A-LIB-1, A-EVAL-1, A-DOC-1, A-WOOD-1, M-STOCK-1]
@ C1 edit
~ A-LIB-1 MUST hold metal stock in the shapes flat bar, plate, round, square, tube (round and square) and angle, each {+size +}with its [-section sizes,-]{+section,+} the alloys [-it-]{+that+} [-comes-]{+its+} [-in,-]{+source names for it,+} and [-the-]{+that+} [-source of its sizes.-]{+source.+}
@ C2 edit
~ A-LIB-1 MUST ship at least five inch and five metric sizes for each shape, among them flat bar 1/4 × 2 in and 6 × 50 mm, and [-the alloys-]{+offer+} aluminium 6061-T6, steel 1018, stainless 304 and brass [-360.-]{+360 where the source sells them, and otherwise the alloy that it does sell.+}
@ C4 edit
~ A-EVAL-1 MUST refuse a length that is not greater than 0, [-and -]a tube whose wall is half its width or {+more, and an angle whose metal is as thick as its leg or +}more.
@ C5 edit
~ A-DOC-1 MUST store the stock and the alloy on the part, give it the process [-cnc in Machining projects,-]{+cnc,+} and offer [-stock.thickness-]{+stock.thickness, of all shapes but plate stock.width,+} and [-stock.width-]{+of+} [-as-]{+a+} [-for-]{+tube+} [-wood.-]{+stock.wall.+}
@ C6 edit
~ A-LIB-1 MUST let a space{+ and a member+} add and override sizes in the same way as for [-lumber.-]{+lumber; a size of their own may be chosen in every alloy that the library knows.+}
@ C7 insert after C6
+ A-DOC-1 MUST make with add_stock_bar a part from a stock and a length, and from a plate also a width, at the origin of an empty project and otherwise beside what is there, and change it with edit_stock_bar; the part follows its stock when that is changed.
@ C8 insert after C7
+ A-WOOD-1 MUST keep metal out of the lumber order, the sheet layout, board feet and grain, and list its parts in the cut list below the wood, as made another way.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -9,3 +9,3 @@
 **Given** the shipped library,
-**when** 10 in or 100 mm is made of flat bar 1/4 × 2 in, flat bar 6 × 50 mm, round 1 in, round tube 1 in with a 1/8 wall, and angle 1 × 1 × 1/8 in,
-**then** volumes are 5 in³, 30000 mm³, 7.854, 3.436 and 2.344 in³ (± 0.1 %); every shape has at least five sizes per unit system and every size a source.
+**when** 10 in, or of the metric bar 100 mm, is made of flat bar 1/4 × 2 in, flat bar 6 × 50 mm, round 1 in, round tube 1 in with a 1/8 wall, and angle 1 × 1 × 1/8 in,
+**then** volumes are 5 in³, 30000 mm³, 7.854, 3.436 and 2.344 in³ (± 0.1 %); every shape has at least five sizes per unit system and every size a source and at least one alloy.
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,4 +8,4 @@
 
-**Given** a square tube of 1 in,
-**when** a wall of 1/2 in, or a length of 0, is asked for,
-**then** both are refused, naming the wall and the length.
+**Given** a square tube of 1 in, and an angle of 1 in,
+**when** a wall of 1/2 in, metal of 1 in for the angle, or a length of 0, is asked for,
+**then** each is refused, naming the wall, the thickness and the length.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Where a bar lies and what it follows
+verifies: [C7]
+---
+
+GoogleTest.
+
+**Given** an empty project,
+**when** 10 in of an angle and then of a round bar are made, and the stock of a part is exchanged for another one and its length is changed,
+**then** the first lies from the origin and the second beside it, each with a name of its own, and the part has the section of the new stock and the new length.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: Not with the wood
+verifies: [C8]
+---
+
+GoogleTest.
+
+**Given** a project with a part of metal,
+**when** the parts for the cut list, the lumber order and the sheet layout are read,
+**then** the metal part is named as made another way and is in none of them; a cut from a board and a panel from boards refuse metal, and a bar refuses a board.
--- a/prose.md
+++ b/prose.md
@@ -1,5 +1,7 @@
-**Requirement.** Metal stock works like lumber. There are six shapes: flat bar, plate, round, square, tube (round or square) and angle. Each has at least five inch and five metric sizes, and comes in aluminium 6061-T6, steel 1018, stainless 304 or brass 360. Pick a size, give a length, and a solid with exactly that section appears; tubes are hollow. The part remembers the stock and the alloy for its drawing and for the CNC job. `stock.thickness` and `stock.width` work as they do for wood. A space can add its own sizes. A length of zero or an impossible tube wall is refused.
+**Requirement.** Metal stock works like lumber. There are six shapes: flat bar, plate, round, square, tube (round or square) and angle, in inch and in metric sizes. Pick a size and an alloy, give a length, and a solid with exactly that section appears; tubes are hollow. A plate is cut to a width as well. The part remembers the stock and the alloy, for its drawing and for the CNC job. `stock.thickness` and `stock.width` work as they do for wood; a tube also has `stock.wall`, and a plate has no width of its own. A space or a member can add sizes. A length of zero or an impossible tube wall is refused.
 
-**Rationale.** MC-1 asks for inch and metric sizes of these shapes (SRC-15#p20). The sources give no sizes or alloys: the lists are assumed and should be checked against what the space's supplier sells. Real angle has rounded inside corners; square ones are a simplification.
+**Rationale.** MC-1 asks for inch and metric sizes of these shapes (SRC-15#p20). It gives none, so they come from what two dealers sell, read on 2026-12-28: the inch sizes from the product pages of Speedy Metals (https://www.speedymetals.com), the metric ones from the 2026 Metric Metals Reference Guide of Parker Steel (https://www.metricmetal.com). Not every size is sold in every alloy: inch plate of plain steel is A-36 and not 1018, square aluminium tube is 6063-T52, metric aluminium bar is mostly 6060-T6, and some brass is 260, 272, 378 or 385. The library says what the dealer says, and leaves out a size that neither lists.
 
-**Verification.** GoogleTest on section areas.
+The sizes are the ones that metal is sold by, and those that the part is made with. Metal has no difference between a name and a real size as lumber has, but it does have tolerances, which are not in the library: hot rolled steel in particular is a little off. Real angle and square tube have rounded corners; square ones are a simplification. The wall of a tube is given as a measure and not as a gauge, because a gauge number means another thickness for steel than for aluminium.
+
+**Verification.** GoogleTest on section areas; Qt Test for the shelf.
```
