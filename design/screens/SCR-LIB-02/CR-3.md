---
id: SCR-LIB-02.CR-3
target: SCR-LIB-02
kind: revision
version: pending
date: 2026-12-23
issue: "#56"
summary: "as built (#56): Insert as is a list with Insert in the Library rail's details; the mode follows the part's name on its tree row and is changed in the row's menu"
pins: [definition@0.11.2]
from: 2689a390b5f1
to: de706957e0db
---

## Clauses

@ E3 replace
- Insert as | Reference, Part, Footprint | one line explains the choice: "Footprint: cuts its holes into the part it sits on".
+ Insert as | Reference, Part, Footprint, and Insert | one line explains the choice and says whether the part is in the parts list and in exports: "Footprint: cuts its holes into the part it sits on · in the parts list, not exported"; Insert puts the part at the origin as a part of its own, one step of undo.
@ E8 edit
~ Mode chip | on the part's row in the [-tree-]{+tree, after its name+} | [-Footprint,-]{+"NEMA+} [-Part-]{+17+} [-or-]{+stepper+} [-Reference;-]{+·+} [-click-]{+Footprint";+} [-to-]{+Insert+} [-change-]{+as in the row's menu changes+} it.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,6 @@
 The panel appears while a library part is being placed and again when an inserted part is selected. The mode chip keeps the choice visible in the tree.
+
+As built (#56), the panel is the details page of the Library rail (SCR-LIB-01 E4): the size list, the open settings with the
+locked ones under a padlock, Insert as with its line, and Insert. A part is not dragged into the view yet, and choosing an
+inserted part does not bring the panel back: its mode is changed on its row in the tree (E8). The mockup shows the panel as
+designed, beside the view, with what is still to come (E4 to E7, E9).
```
