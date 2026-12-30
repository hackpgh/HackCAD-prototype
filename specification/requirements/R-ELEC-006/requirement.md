---
id: R-ELEC-006
title: Wires, solder bridges and strip cuts
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 6
source: [F-ELEC-3.C6, F-ELEC-3.AC5, F-ELEC-3.AC9, SRC-28#p11]
requires: [R-ELEC-004, R-ELEC-005]
constrained_by: [A-ELEC-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-01.E9, SCR-ELEC-01.E12, SCR-ELEC-01.E13, SCR-ELEC-01.S5, SCR-ELEC-01.I4, SCR-ELEC-01.I5, SCR-ELEC-01.I6, SCR-ELEC-01.I7, SCR-ELEC-01.I8, UXR-ELEC-002, UXR-ELEC-004]
hash: fc9674aba2bb
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-UI-1, R-ELEC-001]
---

C1: A-ELEC-1 MUST add a wire between two free holes, with optional bends at holes in between, in the style `flat` or `flexible`; a wire on the underside of a perfboard, stripboard or bus-pattern board MAY also end at a pad that holds a leg, but not at a cut.
C2: A-ELEC-1 MUST record a flat wire's length as the sum of its straight pieces between holes, rounded up to the next 0.1 in.
C3: A-ELEC-1 MUST connect the pins that a new wire or bridge joins in the netlist when they are not yet connected, under the merge rules of R-ELEC-001, and A-UI-1 MUST name the connection that this adds to the circuit beside a button that undoes it.
C4: A-ELEC-1 MUST refuse a wire whose ends are already joined with `already_joined`, and a wire that would join two nets with given names with `net_name_conflict`, changing nothing.
C5: A-ELEC-1 MUST give a wire the colour of its net: red for a supply net, black for a ground net, and otherwise a colour that stays the same for that net, taken from a palette without red and black.
C6: A-ELEC-1 MUST switch a solder bridge on or off between two pads that are next to each other in a row or column of a perfboard or bus-pattern board, and refuse it on other boards or between other pads; a trail over more than two pads MUST add the bridges that are missing between them.
C7: A-ELEC-1 MUST switch a strip cut on or off at a free hole of a stripboard, which splits the strip into the parts on either side of that hole.
C8: A-ELEC-1 MUST keep the connection in the netlist when its wire, bridge or uncut strip is removed, so that it counts as unmade, and remove it only with the separate command Remove connection.
C9: A-UI-1 MUST offer an underside view that is mirrored left to right, labelled "Underside (flipped on X)", in which bridges, cuts and underside wires are edited and top-side parts are ghosts.
V1: Wires on 5V are red and on GND black; a wire from the 5V rail to the GND rail is refused; deleting a wire brings back one open connection.
