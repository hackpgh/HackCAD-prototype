**Requirement.** Pointed bits cut wider as they go deeper, so the depth is worked out from the width that the model asks for.

- The toolpath engine must set a countersink's depth so that its diameter at the surface matches the hole's countersink diameter within 0.05 mm, for the angle of the bit that is used.
- The toolpath engine must engrave a line along its centre at the depth that gives the line's width, taking the bit's angle and tip width into account.
- The toolpath engine must V-carve closed shapes by varying the depth so that the bit touches both edges, and must not cut outside the shape by more than 0.02 mm.
- The toolpath engine must limit every V-cut to the bit's cutting length and to the stock's thickness less 1 mm, must flatten the floor at that depth, and must report where a floor was flattened.
- The toolpath engine must report lines narrower than the bit's tip as "will be wider than drawn", with both widths.

**Rationale.** Fine lines need a pointed bit; a flat one would leave blunt grooves (SRC-20#p20). Without a depth limit, a wide letter could be cut straight through the board.

**Verification.** GoogleTest with trigonometric reference values. A 60 degree bit engraves the fence scale's 0.02 in lines at 0.44 mm deep.
