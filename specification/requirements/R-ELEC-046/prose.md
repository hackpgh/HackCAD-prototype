**Requirement.** The schematic gets a proper layout: supply at the top, ground at the bottom, the controller in the middle with its pins grouped by function, inputs on its left and outputs on its right. Lines that would be long or cross many others are replaced by matching net labels. In a small drawing a line of up to 30 steps stays, because it is easier to follow than two labels.

Symbols can be moved and turned, with the mouse or with the arrow keys and R, and their lines follow. From the first move on the positions of all symbols are kept in the project, and nothing that happens on a board or breadboard disturbs them. Until then the drawing is worked out from the circuit each time, so a new connection to the controller can arrange it anew. Controllers and other boxes can be moved but not turned. A symbol cannot be put on or close to another one. Tidy layout starts over, after a question.

Symbols are ANSI to start with, as used in the US. IEC symbols can be chosen for the project; R1 then changes from a zigzag to a box. Parts without a symbol of their own are a box with named pins in both styles.

A circuit of more than 500 parts is too large for a drawing that can be read at a glance. The parts after the 500th stand in rows, with net labels only, and no symbol of it can be moved. Tidy layout works beside the window and can be stopped.

Connections still cannot be changed here. Printing and exporting the schematic come after 1.0.

**Rationale.** This completes the first drawing of R-ELEC-015. The schematic is generated from nets, so moving a symbol is only a matter of looks (SRC-28#p15). When a line becomes a label is assumed, and so is the limit of 500 parts. The ANSI shapes follow IEEE Std 315-1975 by way of redrawings that name clause and page (checked 2026-12-30). IEC 60617 itself was not read: the IEC shapes follow the symbol library of KiCad 10.0.9, pictures on Wikimedia Commons and the numbers listed by the German Wikipedia (checked 2027-01-01). Not confirmed are the sign for pushing at a button, the number of the motor symbol and the second contact of the change-over switch in IEC, and in ANSI the motor, the supply bar and the flag of a net.

**Verification.** Core tests check the order of symbols, that positions persist, and with positions at random that no line touches one of another net. A shell test moves a symbol and changes the style.
