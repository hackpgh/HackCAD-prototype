**Requirement.** HackCAD always knows which connections a layout still lacks. For each net it looks at the separate groups of joined holes that hold the net's pins, counting a rail that belongs to the net as a group too. It takes one group less than there are. Each missing connection is drawn as a dashed line, an airwire, along the shortest way.

While the Wire tool is on, the next connection is pointed out: its two strips turn blue with a dashed line between them, and any free hole in each will do. After each wire the next one lights up. Tab skips to the following connection, and after the last it starts again. The order follows the nets in the netlist, shortest first within a net.

The Wires panel ticks each connection when it is made. The status block shows the count, down to "0 unmade". The count and the lines follow a change within 50 ms on a layout with 30 parts.

**Rationale.** Placing nine wires while searching a panel for the next one was slow in the tutorial review (UF-113, SRC-21#p16). With the circuit order of R-ELEC-001, two wires on 5V come first and D2 to S1 is next, as in the tutorial's picture. The 50 ms figure is assumed.

**Verification.** Core tests count the night light before and after each wire. A shell test follows the tool through all nine wires as in step 5.
