**Requirement.** Clicking Schematic draws the circuit with standard ANSI symbols, straight from the netlist. Every part has one symbol with its designator and value (R1, 220 Ω). Every net is drawn as lines or as matching labels. A dot marks a real junction of three or more ends; lines that only cross have none. Symbols do not overlap, and lines do not run through them. A part without a symbol is drawn as a box with pin names.

Adding a part later leaves the other symbols where they are.

The schematic is for reading. There is no way to draw, delete or change a connection in it, and trying shows "Read-only in this version. Change connections on the breadboard or board."

**Rationale.** The night light's schematic step is accepted in the first electronics stage, so a plain but correct drawing is needed there. R-ELEC-046 adds the better layout, moving symbols and IEC symbols.

**Verification.** A core test reads the drawing back into a netlist and compares. A shell test looks for editing commands.
