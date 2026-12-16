**Requirement.** Lines that can still move are blue with open handles. Lines that cannot are black (white on a dark background) with solid handles. Items in a clash are red with a warning triangle. Geometry projected from other parts is drawn in dashed blue with a link mark, and construction lines in thin dashes. The picture changes as soon as the sketch is solved. While rules clash, the hint bar names them and asks to remove one.

Every state has a shape as well as a colour, and the colours keep a contrast of at least 3:1 in every theme, so the sketch also reads in greyscale or for someone who is colour-blind.

**Rationale.** SRC-27 shows projected geometry in dashed blue, while plain blue means free; the dashes and the link mark keep the two apart. SRC-15 asks for colour-blind-safe colours.

**Verification.** State item names are read after each edit, and a greyscale capture keeps the states apart.

- TC-1 (Qt Test): Blue becomes black.
- TC-2 (Qt Test): Taking a rule away.
- TC-3 (Qt Test): Conflict and projected styles.
- TC-4 (GoogleTest): Contrast in every theme.
- TC-5 (Qt Test): The hint names the rules that fight.
- TC-M1 (manual): Readable without colour.
