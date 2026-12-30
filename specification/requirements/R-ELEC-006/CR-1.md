---
id: R-ELEC-006.CR-1
target: R-ELEC-006
kind: correction
version: pending
date: 2026-12-30
issue: "#127"
summary: "As built: a wire on the underside may end at a pad with a leg but not at a cut, a trail of solder adds the bridges that are missing, and a connection that a wire adds to the circuit is named with an Undo button; a Nano fits a stripboard once its strips are cut (#127)"
from: 6d1f12bd2cd1
to: fc9674aba2bb
---

## Clauses

@ C1 edit
~ A-ELEC-1 MUST add a wire between two free holes, with optional bends at holes in between, in the style `flat` or [-`flexible`.-]{+`flexible`; a wire on the underside of a perfboard, stripboard or bus-pattern board MAY also end at a pad that holds a leg, but not at a cut.+}
@ C3 edit
~ A-ELEC-1 MUST connect the pins that a new wire or bridge joins in the netlist when they are not yet connected, under the merge rules of [-R-ELEC-001.-]{+R-ELEC-001, and A-UI-1 MUST name the connection that this adds to the circuit beside a button that undoes it.+}
@ C6 edit
~ A-ELEC-1 MUST switch a solder bridge on or off between two pads that are next to each other in a row or column of a perfboard or bus-pattern board, and refuse it on other boards or between other [-pads.-]{+pads; a trail over more than two pads MUST add the bridges that are missing between them.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,5 +4,5 @@
 - On stripboard, a click on a free hole cuts the strip there, and another click restores it.
-- The underside view shows the board turned over, mirrored left to right and labelled "Underside (flipped on X)". Bridges, cuts and underside wires are worked on there, with the top parts as ghosts.
+- The underside view shows the board turned over, mirrored left to right and labelled "Underside (flipped on X)". Bridges, cuts and underside wires are worked on there, with the top parts as ghosts. A wire on the underside is soldered to its pads, so it may end at a pad that has a leg in it.
 
-A wire that connects pins which were not connected adds that connection to the netlist. A wire between holes that are already joined, or between two named nets such as 5V and GND, is refused and nothing changes. Deleting a wire does not change the circuit: its connection shows as open again. Remove connection is a separate command that takes it out of the netlist.
+A wire that connects pins which were not connected adds that connection to the netlist, and the message under the board says which one, with **Undo** beside it. A wire between holes that are already joined, or between two named nets such as 5V and GND, is refused and nothing changes. Deleting a wire does not change the circuit: its connection shows as open again. Remove connection is a separate command that takes it out of the netlist.
 
```
