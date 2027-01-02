**Requirement.** Pointing at any hole lights up every hole joined to it: the five holes of a half column, a rail, a piece of strip between two cuts, or pads joined by solder bridges. Wires are not followed, because they lead to other holes that can be pointed at themselves.

A tooltip says which holes these are and what is plugged into them: "Column 19, rows f–j: LDR1 leg, R2 leg". If the holes belong to a net, its name is added. Moving to a hole with the arrow keys gives the same text to a screen reader.

On a stripboard and a perfboard the words are "Strip c, columns 1–24" and "Hole c4". The holes of a rail are counted along the rail, so "−16" is the sixteenth hole and not column 16. On a layout of several breadboards the words end with the number of the board, such as "of board 2". Cuts, bridges and wires are counted, whether drawn in the app or held by a project file.

**Rationale.** The proposals call this the most useful single aid for breadboard work (SRC-28#p10): members see how a breadboard is wired inside without having to learn it first.

**Verification.** A core test checks the group for a breadboard column, a rail, a cut strip and bridged pads. A shell test repeats step 4 of the night light tutorial.
