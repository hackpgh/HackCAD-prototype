**Requirement.** Any board can be shown as a breadboard. HackCAD places the circuit's parts on a half breadboard (or a full one, or several, if they do not fit) and adds wires until every connection is made. Chips and controller boards sit across the channel, and the main supply and ground use the top rails. All positions follow the normal rules for placing parts.

The picture is kept with the project and can be tidied like any breadboard. Making it changes neither the board nor the circuit. Parts that cannot go on a breadboard, such as surface-mounted ones, are listed. If the project already has a breadboard, that one is opened; drawing it again needs a confirmation.

**Rationale.** Members who cannot read a schematic always have a version they recognise (SRC-28#p12). A jumper on the board is only a connection here. The limit of four breadboards is assumed.

**Verification.** Core tests make breadboards for both tutorial circuits and count open connections. A shell test uses it from a project that started with a board.
