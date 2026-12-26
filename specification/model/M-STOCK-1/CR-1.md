---
id: M-STOCK-1.CR-1
target: M-STOCK-1
kind: revision
version: pending
date: 2026-12-26
issue: "#73"
summary: "as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel"
from: 397bf5d24773
to: 732f860f61bc
---

## Clauses

@ F1 edit
~ id: string · key — for example [-ply-3-4-]{+plywood-3-4+}
@ F3 edit
~ form: enum — board,{+ rough (a rough board),+} sheet, bar, plate, round, square, tube, angle or blank
@ F4 edit
~ nominal: [-string-]{+Size+} — [-name-]{+the+} [-size,-]{+thickness+} [-such-]{+and width it is sold+} as[- 2×4-]
@ F6 edit
~ grain: [-enum · optional-]{+bool+} — [-direction of-]{+whether+} the [-grain-]{+direction it lies+} in {+matters; it runs along +}the [-piece-]{+length+}
@ F9 edit
~ [-source:-]{+owner:+} enum — [-builtin,-]{+builtIn,+} space or [-edited-]{+mine: whose word counts for the sizes+} in [-this-]{+the+} [-project-]{+library+}
@ F10 insert after F9
+ source: string — where the sizes come from, with an optional link to the standard
@ F11 insert after F10
+ note: string · optional — what to know before relying on the sizes, such as that they are not confirmed
@ F12 insert after F11
+ sold: string — what the shop calls its size, such as 3/4 in, 2×4 or 4/4
@ F13 insert after F12
+ milled: object · optional — in a project, what a rough board is milled to: thickness or square, and a formula
@ F14 insert after F13
+ library: Size · optional — in a project, the actual sizes before the first change there

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Material as you buy it: a 2×4, a sheet of 3/4 in plywood, a flat bar, a copper-clad blank. It records both the name size and the real size (a 2×4 is 1.5 × 3.5 in; 3/4 in plywood is 23/32 in), because parts are cut from the real one (SRC-15#p6, SRC-15#p47). Members can correct sizes to match their supplier.
+
+The library keeps the entries in `data/stock` and in the folder `stock` of a space and of a member, one JSON file per change. A project keeps its own copy of each stock it uses. `grade` and `unitCost`, and the forms for metal and blanks, come with the issues that need them.
```
