---
id: R-ELEC-014.CR-1
target: R-ELEC-014
kind: correction
version: pending
date: 2026-12-30
issue: "#128"
summary: "Three views and the first schematic as built: the layout used last is remembered until the project is closed, one board is edited at a time, and the schematic cannot be misread: every pin once, no two nets on one line, no name over another, the same drawing on every platform (#128)"
from: 07089b85d24a
to: 822a266fd09e
---

## Clauses

@ C1 edit
~ A-UI-1 MUST show a Board · Breadboard · Schematic switcher at the top left of the electronics viewport and open the [-last used -]layout of the chosen [-kind.-]{+kind that was used last since the project was opened, or else the newest.+}
@ C2 edit
~ A-UI-1 MUST offer a split view of any two of them side by [-side.-]{+side, in which one board is edited and "Edit here" changes to the other.+}
@ C6 edit
~ A-REND-1 MUST draw extra connections with a red outline and the label [-"Extra-]{+"⚠ Extra+} connection".

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,5 +1,5 @@
-**Requirement.** A switcher at the top left of the viewport changes between Board, Breadboard and Schematic. Split shows any two side by side. All three show the project's one netlist.
+**Requirement.** A switcher at the top left of the viewport changes between Board, Breadboard and Schematic. Over each view stand its name and what it is for. Split shows any two side by side; the tools work on one board at a time, and "Edit here" over the other changes to it. All three show the project's one netlist. The layout used last is remembered until the project is closed.
 
 - Selecting a part, net or connection anywhere highlights it in the other views and in the tree.
-- Adding or removing a connection on a board or breadboard changes the netlist. The other layouts are not touched. They show the difference instead: a dashed airwire for a connection they lack, and a red outline with "Extra connection" for copper or wire that joins something the netlist no longer joins.
+- Adding or removing a connection on a board or breadboard changes the netlist. The other layouts are not touched. They show the difference instead: a dashed airwire for a connection they lack, and a red outline with "⚠ Extra connection" for copper or wire that joins something the netlist no longer joins.
 - A view with nothing to show offers to add a board or, once available, a breadboard picture.
```
