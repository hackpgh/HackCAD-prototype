---
id: R-ELEC-006
title: Wires, solder bridges and strip cuts
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 6
source: [F-ELEC-3.C6, F-ELEC-3.AC5, F-ELEC-3.AC9, SRC-28#p11]
requires: [R-ELEC-004, R-ELEC-005]
constrained_by: [A-ELEC-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-01.E9, SCR-ELEC-01.E12, SCR-ELEC-01.E13, SCR-ELEC-01.S5, SCR-ELEC-01.I4, SCR-ELEC-01.I5, SCR-ELEC-01.I6, SCR-ELEC-01.I7, SCR-ELEC-01.I8, UXR-ELEC-002, UXR-ELEC-004]
hash: 6d1f12bd2cd1
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST add a wire between two free holes, with optional bends at holes in between, in the style `flat` or `flexible`.
C2: A-ELEC-1 MUST record a flat wire's length as the sum of its straight pieces between holes, rounded up to the next 0.1 in.
C3: A-ELEC-1 MUST connect the pins that a new wire or bridge joins in the netlist when they are not yet connected, under the merge rules of R-ELEC-001.
C4: A-ELEC-1 MUST refuse a wire whose ends are already joined with `already_joined`, and a wire that would join two nets with given names with `net_name_conflict`, changing nothing.
C5: A-ELEC-1 MUST give a wire the colour of its net: red for a supply net, black for a ground net, and otherwise a colour that stays the same for that net, taken from a palette without red and black.
C6: A-ELEC-1 MUST switch a solder bridge on or off between two pads that are next to each other in a row or column of a perfboard or bus-pattern board, and refuse it on other boards or between other pads.
C7: A-ELEC-1 MUST switch a strip cut on or off at a free hole of a stripboard, which splits the strip into the parts on either side of that hole.
C8: A-ELEC-1 MUST keep the connection in the netlist when its wire, bridge or uncut strip is removed, so that it counts as unmade, and remove it only with the separate command Remove connection.
C9: A-UI-1 MUST offer an underside view that is mirrored left to right, labelled "Underside (flipped on X)", in which bridges, cuts and underside wires are edited and top-side parts are ghosts.
V1: Wires on 5V are red and on GND black; a wire from the 5V rail to the GND rail is refused; deleting a wire brings back one open connection.
<!-- file: TC-1.md -->
---
id: TC-1
title: Wires and the netlist
verifies: [C1, C2, C3, C4, C8]
---

GoogleTest.
Given a half breadboard with the night-light parts and an empty netlist, when a flat wire is added from b7 to e18 with a bend at b18, then its length is 1.4 in and U1's pin in column 7 and R1.1 are on one net.
When a second wire is added between the same two columns, then the result is `already_joined`.
Given rails named 5V and GND, when a wire is added between them, then the result is `net_name_conflict` and the layout is unchanged.
When the first wire is deleted, then the net still holds both pins and the layout has 1 more unmade connection; when Remove connection is run, then the pins are on no common net.
<!-- file: TC-2.md -->
---
id: TC-2
title: Bridges and cuts
verifies: [C6, C7]
---

GoogleTest.
Given a 24 × 18 perfboard, when the bridge between pads (3,3) and (4,3) is switched on, then they are one group, and switched again they are two; a bridge between (3,3) and (5,3) or (4,4) is refused.
Given a stripboard, when hole 10 of strip 3 is cut, then holes 1 to 9 and 11 to 24 are two groups; cutting a hole that holds a lead is refused.
When a bridge is tried on a breadboard, then it is refused.
<!-- file: TC-3.md -->
---
id: TC-3
title: Colours and underside
verifies: [C5, C9]
---

Qt Test.
Given the night light wired, then every wire on 5V is red, every wire on GND is black, and the wires of D2, D9 and A0 have three different colours, none of them red or black, that are the same after reopening the project.
When Underside is turned on for a perfboard, then column 1 is at the right, the label reads "Underside (flipped on X)", parts are drawn as ghosts, and a click between two pads makes a bridge that is also there after turning it off.
<!-- file: prose.md -->
**Requirement.** The Wire tool joins two free holes. A wire can bend at holes on the way and is either a flat jumper, whose length is recorded in steps of 0.1 in, or a flexible lead. Its colour follows its net: red for a supply such as 5V, black for ground, and another fixed colour for every other net.

- On perfboard and bus-pattern boards, a click between two neighbouring pads makes a solder bridge, and another click removes it. Dragging over a row of pads makes a trail.
- On stripboard, a click on a free hole cuts the strip there, and another click restores it.
- The underside view shows the board turned over, mirrored left to right and labelled "Underside (flipped on X)". Bridges, cuts and underside wires are worked on there, with the top parts as ghosts.

A wire that connects pins which were not connected adds that connection to the netlist. A wire between holes that are already joined, or between two named nets such as 5V and GND, is refused and nothing changes. Deleting a wire does not change the circuit: its connection shows as open again. Remove connection is a separate command that takes it out of the netlist.

**Rationale.** A wire is how a circuit is built, while the netlist is what it should be. If deleting a wire also deleted the connection, every view would lose it without a word (SRC-28#p12: nothing is silently rewired). The rule for deleting is assumed from that text.

**Verification.** Core tests cover each tool, each refusal and the netlist effects; a shell test checks colours and the underside view.
