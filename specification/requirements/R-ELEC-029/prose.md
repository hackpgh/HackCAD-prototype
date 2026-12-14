**Requirement.** While parts are placed on a board, the outline of the case is shown around it as a violet dashed reference, so the member can judge where hands and edges will be. Before there is a case, an outline 10 mm outside the board stands in. It is only a guide and never becomes part of the board.

Place from case positions a part from the case. The member selects the display and clicks the screen window, and the display is centred on it. A button is put concentric with its round opening. The relation is kept: when the window moves, the display moves too, and automatic layout leaves it alone.

Each such relation has a driving side, shown on its chip. "Case → Part" means that the opening positions the part. "Part → Case" means that the part positions the opening. The side that existed first drives. A click on the arrow reverses it. A choice that would make both depend on each other is refused with both names.

**Rationale.** Controls had to be placed before the case could be seen, which was a high-severity problem (UF-55). Place from case is the shortest way to "the screen and buttons line up with the case" (SRC-28#p19). The stand-in outline uses the tutorial's 10 mm offset (SRC-19#p12), which makes 240 × 108 mm for this board; the tutorial's text says 240 × 105 mm, which does not add up.

**Verification.** Core tests move openings and parts in both directions and try a loop. A shell test places a display from a window.
