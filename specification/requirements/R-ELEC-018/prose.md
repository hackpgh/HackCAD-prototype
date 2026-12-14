**Requirement.** A jumper is a short wire soldered on the parts side that hops over a trace. Make jumper (J) works on a selected airwire, trace or overlap. HackCAD adds two jumper pads (a 0.9 mm hole in a 2.0 mm copper ring), joins them with a wire, and routes the rest of the connection in copper.

- The pads are as close together as the rules allow, in steps of 0.1 in, so a pre-cut wire fits. The longest jumper is 2.0 in. If none fits, nothing changes and the reason is given.
- Jumpers are parts named J1, J2 and so on, with their length shown. Their holes go to the drill job, their pads into the copper, and their wires into the parts list and build sheet.
- Use 0 Ω resistor swaps the wire for a resistor of that span.
- On the breadboard and in the schematic a jumper is just a connection, because electrically it is one.
- Make trace turns a jumper back into copper if there is a path; otherwise the jumper stays and the message says what is in the way.
- Jumper pads can also be placed by hand before routing.
- In 3D a jumper is a wire 1 mm above the board.

For the night light's 5V connection, the result is J1 with its pads 0.3 in apart, and all 10 connections are made.

**Rationale.** On a single copper side two crossing connections cannot both be traces. A jumper keeps the board single-sided (SRC-21#p12). Showing the length lets a member see beforehand that the wire is in stock (SRC-21#p16). The limit of 2.0 in is assumed.

**Verification.** Core tests make and undo jumpers on a fixture board. A shell test does step 10 of the tutorial.
