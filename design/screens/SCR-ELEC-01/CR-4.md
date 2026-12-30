---
id: SCR-ELEC-01.CR-4
target: SCR-ELEC-01
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: fbe68e606d21
to: eff111898e53
---

## Clauses

@ E1 edit
~ View switcher | Board · Breadboard · Schematic | top left of the viewport; the current view is filled; Split shows any two side by [-side-]{+side. Not built yet (#128)+}
@ E8 edit
~ Wires panel | the netlist's connections | one row per connection still to make, ticked when made; the next one is marked; heading "Wires × 2 · 7 to [-go"-]{+go". Not built yet (#127)+}
@ E9 edit
~ Wire style | "Flat jumper" or "Flexible" | applies to the next wire; flat wires lie straight and show their length in [-inches-]{+inches. Not built yet (#127)+}
@ E10 edit
~ Promote | "Milled board", "Perfboard" | opens [-DLG-ELEC-02-]{+DLG-ELEC-02. Not built yet (#129)+}
@ E11 edit
~ Next connection | the first connection still to make | while the Wire tool is on, its two strips turn blue with a dashed line between [-them-]{+them. Not built yet (#127)+}
@ E12 edit
~ Wire, Bridge, Cut strip tools | Electronics toolbar | Bridge is shown for perfboard and bus-pattern boards, Cut strip for [-stripboard-]{+stripboard. Not built yet (#127)+}
@ E13 edit
~ Underside | a toggle beside the view switcher | shows the board turned over, labelled "Underside (flipped on X)", with top parts as [-ghosts-]{+ghosts. Not built yet (#127)+}
@ E14 edit
~ Status block | unmade connections of this layout | lower right; reads "7 unmade", then "0 unmade" when the layout is [-complete-]{+complete. Not built yet (#127)+}
@ S2 edit
~ state no connections yet: the netlist has no connections → the Wires panel reads "No connections yet. Draw a wire, paste a pin list, or choose a pin [-map."-]{+map.". Not built yet (#127)+}
@ S3 edit
~ state complete: no connection left → the Wires panel reads "Every connection is made." with a green [-tick-]{+tick. Not built yet (#127)+}
@ S4 edit
~ state extra wire: a wire joins pins that the netlist does not → the wire has a red outline and the marker "Extra [-connection"-]{+connection". Not built yet (#127)+}
@ S5 edit
~ state two named nets: a wire would join 5V and GND → the wire is not added, and the hint bar reads "This wire would join 5V and GND. Nothing was [-added."-]{+added.". Not built yet (#127)+}
@ I4 edit
~ W starts the Wire tool; click a hole, optional holes to bend at, then the last hole; the next connection then lights up; Tab skips to the following one; Esc [-stops-]{+stops. Not built yet (#127)+}
@ I5 edit
~ with Bridge, click between two pads to join them and again to part them; drag over a row of pads for a solder [-trail-]{+trail. Not built yet (#127)+}
@ I6 edit
~ with Cut strip, click a hole to cut the strip there and again to restore [-it-]{+it. Not built yet (#127)+}
@ I7 edit
~ Delete on a wire removes the wire; its connection shows as a dashed line again, and the hint bar offers "Remove the connection [-too"-]{+too". Not built yet (#127)+}
@ I8 edit
~ right-click a connection ▸ Remove connection takes it out of the [-netlist-]{+netlist. Not built yet (#127)+}

## Files

(none)
