**Requirement.** A jumper is a short wire soldered on the parts side that hops over a trace. Make jumper (J) works on a selected airwire or trace; overlaps follow with #132. HackCAD adds two jumper pads (a 0.9 mm hole in a 2.0 mm copper ring), joins them with a wire, and routes the rest of the connection in copper.

- The pads are as close together as the rules allow, in steps of 0.1 in, so a pre-cut wire fits. The longest jumper is 2.0 in. If none fits, nothing changes and the reason is given.
- Jumpers are parts named J1, J2 and so on, with their length shown. Their holes go to the drill job, their pads into the copper, and their wires into the parts list (and the build sheet, when there is one).
- Use 0 Ω resistor swaps the wire for a resistor of that span.
- On the breadboard and in the schematic a jumper is just a connection, because electrically it is one.
- Make trace turns a jumper back into copper if there is a path; otherwise the jumper stays and the message says what is in the way.
- A jumper can also be placed by hand: light a net and right-click an empty place of the board. Its pads can have another ring and drill, for one jumper in its panel or for all new ones in the setup of the machine.
- In 3D a jumper is a wire 1 mm above the board.

For the night light's 5V connection, the result is J1 with its pads 0.2 in apart, and all 10 connections are made.

**Rationale.** On a single copper side two crossing connections cannot both be traces. A jumper keeps the board single-sided (SRC-21#p12). Showing the length lets a member see beforehand that the wire is in stock (SRC-21#p16). The limit of 2.0 in is assumed.

**As built (#129).**

- The paper said 0.3 in for the night light. Two rings of 2.0 mm beside one trace of 0.6 mm, with 0.4 mm of gap on both sides, need 3.4 mm, so 0.2 in (5.08 mm) is the shortest that fits.
- A jumper belongs to the board and not to the circuit. It is therefore not in the library: there it would be a part of the schematic (C8).
- Swapped for a resistor it is numbered as one, such as R3, and back again J1. The resistor has the size and the lead span (0.2 to 1.2 in) of the resistor in the library.
- The wire is drawn 0.644 mm thick, which is 22 AWG ([American wire gauge](https://en.wikipedia.org/wiki/American_wire_gauge), after ASTM B258, checked 2027-01-01). The papers name no wire; 22 AWG is a choice of our own.
- A placed jumper cannot be dragged; delete it and place it again. Tidy routing leaves the traces of a net with a jumper as they are. A wire over a part or over another wire is an error of the design check.
- Assist never adds a jumper by itself. Where it finds no way it offers Make jumper.
- A board linked from KiCad takes no jumpers.

**Verification.** Core tests make and undo jumpers on a fixture board. A shell test does step 10 of the tutorial.
