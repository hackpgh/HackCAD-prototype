---
id: R-CAM-036.CR-6
target: R-CAM-036
kind: revision
version: pending
date: 2027-01-02
issue: "#442"
summary: "as built (#442): a hole drawn as a ring with a wide line is named with its place and its size at each edge of the line, the member chooses which one counts when the line is wider than 0.1 mm, and the choice is kept with the board and used for the next file of the same name"
from: 5867bedb1e6a
to: fc92f62af8b1
---

## Clauses

@ meta.design
- [DLG-CAM-07.E4, SCR-CAM-05.E2]
+ [DLG-CAM-07.E1, DLG-CAM-07.E3, DLG-CAM-07.E4, SCR-CAM-05.E2]
@ C16 insert after C15
+ A-CAM-1 MUST name a hole that is drawn as a ring with a line wider than 0.05 mm, with its place and its size inside the line, at the middle of it and outside, MUST say which of the three was taken, and MUST NOT make a job while such a line is wider than 0.1 mm and the member has not chosen one.
@ C17 insert after C16
+ A-CAM-1 MUST keep what the member chose about the lines of a layer with the board, and use it for the next file of that layer with the same name until the member chooses otherwise.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Holes drawn as rings
+verifies: [C16, C17]
+---
+
+**Runner.** GoogleTest (core) and Qt Test (shell)
+
+**Given** files of holes with circles of 1 mm and lines of 0.05, 0.1 and 0.3 mm, as SVG circles, as DXF polylines of two arcs and as a filled circle with a line around it.
+
+**When** each is imported, without a choice and with each of the three.
+
+**Then** the thin line says nothing; the line of 0.1 mm gives a hole of 1 mm and a note with the place and the three sizes; the line of 0.3 mm makes no job until one is chosen, and then gives 0.7, 1 or 1.3 mm; a choice that leaves nothing of a hole is refused. A newer file of the same name is read the same way, also after the project was saved and opened again; another file is asked about, and a choice made now counts more than an older one.
--- a/prose.md
+++ b/prose.md
@@ -16,4 +16,6 @@
 - The toolpath engine must hold back holes, openings and the outline of a board with copper when it cannot be worked out where the copper lies, for example after the body of the board was changed in Model.
+- The toolpath engine must name a hole that is drawn as a ring with a line wider than 0.05 mm, with its place and its size inside the line, at the middle of it and outside. It must say which of the three was taken, and must not make a job while such a line is wider than 0.1 mm and the member has not chosen one.
+- The toolpath engine must keep what the member chose about the lines of a layer with the board, and use it for the next file of that layer with the same name until the member chooses otherwise.
 
-**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts of the test board are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Openings got no tabs and came before the holes until #125 (#441). A hole drawn as a wide ring is read at the middle of its line (#442). A hole that stays blind is named and not refused, as a member may want it. Until a review (#125), a small opening blocked the whole job because its four tabs did not fit. No board has been milled yet.
+**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts of the test board are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Openings got no tabs and came before the holes until #125 (#441). A hole drawn as a wide ring was read at the middle of its line without a word until #442. A file does not say which edge of a line is the hole, and with a line of 0.3 mm the sizes differ by up to 0.6 mm, so the member is asked once for the whole file. The limits are ours: a line of 0.05 mm changes no drill, as a drill may differ as much from its hole, and up to 0.1 mm a line is taken for a pen that marks the edge, at the middle of it, with a note. A hole that stays blind is named and not refused, as a member may want it. Until a review (#125), a small opening blocked the whole job because its four tabs did not fit. No board has been milled yet.
 
```
