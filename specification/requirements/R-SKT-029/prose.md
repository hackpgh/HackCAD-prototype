**Requirement.** Two lines that meet make four angles. For a 105° corner they are 105° inside, 255° outside, and 75° on either side. All four are shown before anything is placed, and the one under the mouse is bold. A click places that one. This also works for lines that would only meet if they were longer.

The dimension stays with the angle that was chosen. To change it later, right-click it and choose Flip to 75° or Flip to 255°; the number changes and nothing moves. Angles are typed in degrees and may be formulas such as 90 + tilt. They must lie between 0° and 360°.

**Rationale.** SRC-18: "Angles are where members most often get the 'wrong' angle (75° instead of 105°), so HackCAD shows all four choices before you commit."

**Verification.** At a 105° corner the four labels, the placed value and the geometry after a flip are read.

- TC-1 (Qt Test): Four candidates.
- TC-2 (Qt Test): The choice is kept.
- TC-3 (GoogleTest): Flip moves nothing.
- TC-4 (GoogleTest): Lines that do not touch.
