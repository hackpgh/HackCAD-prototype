**Requirement.** The Wire tool joins two free holes. A wire can bend at holes on the way and is either a flat jumper, whose length is recorded in steps of 0.1 in, or a flexible lead. Its colour follows its net: red for a supply such as 5V, black for ground, and another fixed colour for every other net.

- On perfboard and bus-pattern boards, a click between two neighbouring pads makes a solder bridge, and another click removes it. Dragging over a row of pads makes a trail.
- On stripboard, a click on a free hole cuts the strip there, and another click restores it.
- The underside view shows the board turned over, mirrored left to right and labelled "Underside (flipped on X)". Bridges, cuts and underside wires are worked on there, with the top parts as ghosts. A wire on the underside is soldered to its pads, so it may end at a pad that has a leg in it.

A wire that connects pins which were not connected adds that connection to the netlist, and the message under the board says which one, with **Undo** beside it. A wire between holes that are already joined, or between two named nets such as 5V and GND, is refused and nothing changes. Deleting a wire does not change the circuit: its connection shows as open again. Remove connection is a separate command that takes it out of the netlist.

**Rationale.** A wire is how a circuit is built, while the netlist is what it should be. If deleting a wire also deleted the connection, every view would lose it without a word (SRC-28#p12: nothing is silently rewired). The rule for deleting is assumed from that text.

**Verification.** Core tests cover each tool, each refusal and the netlist effects; a shell test checks colours and the underside view.
