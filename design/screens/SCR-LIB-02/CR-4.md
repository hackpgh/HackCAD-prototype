---
id: SCR-LIB-02.CR-4
target: SCR-LIB-02
kind: revision
version: pending
date: 2026-12-25
issue: "#65"
summary: "as built (#65): parts are dragged into the view with a red ghost of the cut, the mode is a chip on the tree row, and a machine is a library part with its travel box"
pins: [definition@0.11.2]
from: de706957e0db
to: cea8bca256f6
---

## Clauses

@ E5 edit
~ Ghost cut | Footprint only | red-tinted ghost of the material that will be removed, {+seen through the host; it +}follows the [-drag.-]{+drag, and stays after the drop until Enter or Esc.+}
@ E8 edit
~ Mode chip | on the part's row in the tree, [-after-]{+at the right of+} its name | [-"NEMA-]{+"Footprint",+} [-17-]{+with+} [-stepper-]{+"·+} [-·-]{+free"+} [-Footprint";-]{+when the part is not joined; a click on the chip, or+} Insert as in the row's [-menu-]{+menu,+} changes [-it.-]{+it, and each entry says whether the part is in the parts list and exported: "Reference · not in the parts list, not exported".+}
@ E9 replace
- Travel envelope | switch on machine references | shows the space in which the machine moves.
+ Travel envelope | switch in the chip's and the row's menu of a machine, on by default | shows the space in which the machine moves as a see-through box with dashed edges; amber, with "In the travel box: …" and the names, when bodies reach into it.
@ S1 edit
~ dragging over nothing: the part follows the pointer on the ground [-plane.-]{+plane, or across the view where the ground is not in sight.+}
@ I1 replace
- entry: dragging a card from SCR-LIB-01.
+ entry: dragging a card, or the picture of the details, from SCR-LIB-01 onto a face of the model, or beside it.
@ I2 edit
~ {+after the drop a click moves the part, +}Enter accepts, Tab shows the next option, Shift+Tab the one before, Esc leaves the part where it is, and a second Esc removes it.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3,4 +3,8 @@
 As built (#56), the panel is the details page of the Library rail (SCR-LIB-01 E4): the size list, the open settings with the
-locked ones under a padlock, Insert as with its line, and Insert. A part is not dragged into the view yet, and choosing an
+locked ones under a padlock, Insert as with its line, and Insert. Choosing an
 inserted part does not bring the panel back: its mode is changed on its row in the tree (E8). The mockup shows the panel as
-designed, beside the view, with what is still to come (E4 to E7, E9).
+designed, beside the view.
+
+As built (#65), a part is dragged from the rail into the view, with the ghost cut (E5), and is added with Enter; the travel
+envelope (E9) is switched in the machine's menu in the tree, for as long as the project is open, rather than on the panel. The snap
+marks, the matched colours, the join proposal with Tab, the list of hosts and typed places (E4, E6, E7, S2, A1) are still to come.
```
