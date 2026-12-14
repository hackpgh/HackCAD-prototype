**Requirement.** Where copper of two different nets touches or comes closer than the clearance, the place is hatched in red at once, while the part is still being dragged. Traces of the same net may meet freely.

Beside the hatch stands a small chip with the first of three fixes; "more ▾" shows the other two:

1. Move the part back to where it was.
2. Route these two traces again.
3. Make a jumper.

The card under the board lists the same overlaps and fixes. A fix that would not help is shown greyed with the reason, such as "No room for a jumper". Moving the part back restores the board exactly as it was.

The move itself is never blocked. As long as an overlap remains, the board cannot be milled: Mill this board is disabled with "Clear 1 overlap first.", and an existing job for the board cannot be posted.

**Rationale.** In the first design the fixes were only in the card, far from the problem (SRC-21#p16). Blocking the milling and not the move lets a member pass through a bad position on the way to a good one, while a short circuit never reaches the machine.

**Verification.** Core tests cause overlaps and apply each fix. A shell test does step 9 of the night light tutorial.
