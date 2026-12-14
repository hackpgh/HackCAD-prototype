**Requirement.** When a sketch that already made something is opened, a strip under the toolbar shows the steps built on it, directly or through other steps, in build order: "Extrude 1 › Fillet 2 › Shell 1". A click on a chip opens that step's panel while the sketch stays open behind it; closing the panel returns to the sketch. If the sketch change makes a step impossible, its chip turns red with a one-line reason such as "wall thicker than the part" and offers Fix. The steps after it turn grey. The sketch change itself is always accepted. A spinner shows which steps are being rebuilt. If there are too many chips, the strip ends in "+3", which opens the full list.

**Rationale.** The path from a sketch to the steps built on it is what members miss most in other tools (SRC-28#p5). Blocking the edit would leave them stuck between two steps that need each other.

**Verification.** A part with a sketch, an extrude, a fillet and a shell is edited until the shell fails.
