---
id: M-STOCK-1.CR-3
target: M-STOCK-1
kind: correction
version: pending
date: 2026-12-28
issue: "#84"
summary: "as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood"
from: f52d76bcf9c1
to: b202cf5cbc74
---

## Clauses

@ F2 edit
~ material: string — for example birch plywood, [-A36-]{+FR4+} [-steel-]{+copper-clad,+} or [-FR4-]{+of+} [-copper-clad-]{+metal the alloy, such as Steel 1018+}
@ F3 edit
~ form: enum — board, rough (a rough board), sheet, [-bar,-]{+bar (a flat one),+} plate, round, square, [-tube,-]{+round_tube,+} [-angle-]{+square_tube+} or [-blank-]{+angle; blanks come with F-CAM-1+}
@ F5 edit
~ actual: Size — real thickness, width and {+length; a tube has a wall too, metal has no +}length{+ and a plate no width+}
@ F15 insert after F14
+ alloys: list of string · optional — in the library, of a metal: what its source sells it in; the project's copy has the chosen one as its material
@ F16 insert after F15
+ unit: enum · optional — in the library: in or mm, the one that it is sold by
@ I1 edit
~ Every actual size{+ that a form has+} MUST be greater than zero

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-The library keeps the entries in `data/stock` and in the folder `stock` of a space and of a member, one JSON file per change. A project keeps its own copy of each stock it uses. `grade` and `unitCost`, and the forms for metal and blanks, come with the issues that need them.
+The library keeps the entries in `data/stock` and in the folder `stock` of a space and of a member, one JSON file per change. A project keeps its own copy of each stock it uses. A metal is one entry for each size with the list of its alloys; the copy of a project is of one alloy, and is called after both. `grade` and `unitCost`, and blanks, come with the issues that need them.
```
