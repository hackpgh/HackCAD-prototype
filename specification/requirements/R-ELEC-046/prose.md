**Requirement.** The schematic gets a proper layout: supply at the top, ground at the bottom, the controller in the middle with its pins grouped by function, inputs on its left and outputs on its right. Lines that would be long or cross many others are replaced by matching net labels.

Symbols can be moved and turned to tidy the drawing, and their lines follow. The positions are kept in the project, and nothing that happens on a board or breadboard disturbs them. Tidy layout starts over, after a question.

Symbols are ANSI to start with, as used in the US. IEC symbols can be chosen for the project; R1 then changes from a zigzag to a box.

Connections still cannot be changed here. Printing and exporting the schematic come after 1.0.

**Rationale.** This completes the first drawing of R-ELEC-015. The schematic is generated from nets, so moving a symbol is only a matter of looks (SRC-28#p15). When a line becomes a label is assumed.

**Verification.** Core tests check the order of symbols and that positions persist. A shell test moves a symbol and changes the style.
