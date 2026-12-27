---
id: R-WOOD-012.CR-1
target: R-WOOD-012
kind: correction
version: pending
date: 2026-12-27
issue: "#78"
summary: "as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit"
from: 3b02b1fea756
to: fb873accd5f3
---

## Clauses

@ C1 edit
~ A-WOOD-1 MUST propose a build order that begins with the part that has the most joints and adds one part per step, each joined to a part already placed, in the order the joints were [-made.-]{+made; parts without a joint to them MUST come last, bought parts among the others, and references and the screws of a joint MUST be left out.+}
@ C4 edit
~ A-WOOD-1 MUST warn about an order in which a part cannot be moved in because parts already placed block its direction, naming [-them.-]{+them; the order stays as it is.+}
@ C5 edit
~ A-REND-1 MUST play the order at 1 s per step,{+ the first part included,+} and jump from step to step without movement when the system asks for reduced motion.
@ C6 edit
~ A-UI-1 MUST offer the slider, Play, the numbered list with dragging, and the arrow keys for single steps, and {+bring back the view as it was when the tool closes, and +}change no part's position in the model.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** The exploded view pulls the parts apart along the directions in which their joints come apart, and plays them back together one at a time. It starts with the part that has the most joints and adds neighbours in the order the joints were made. The member can drag the list into another order, which is kept in the project. If a part could not be put in because others already block its way, HackCAD says which ones. A slider goes from together to apart; Space plays, a second per step; the arrow keys step. With reduced motion turned on in the system, steps change without movement. None of this moves the parts in the model.
+
+**As built (#78).** The tool keeps the name `exploded_view` in the lists of tools; on the screen it is "Test fit", because both halves are on one panel. The first order follows the joints as they were made, also when that leads to a part that cannot go in; HackCAD then says so and leaves the order to the member. A part that no joint holds leaves along the axis on which it lies farthest from the middle.
 
```
