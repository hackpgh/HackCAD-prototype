**Requirement.** The board is held by its blank until the last cut. Copper is isolated first, then holes are drilled from small to large, and the outline comes last.

- The toolpath engine must order a single-sided board as isolation, one drilling operation per hole size from the smallest up, and the outline with tabs.
- The toolpath engine must order a double-sided board as pin holes and top isolation in setup A, and bottom isolation, drilling and the outline in setup B, flipped on X by default.
- The toolpath engine must turn the bottom copper over to match the flip, so that the pads of both sides are concentric with their holes within 0.05 mm.
- The toolpath engine must drill with an owned drill within 0.05 mm of the hole's size, or mark the operation "needs a bit" and name the nearest one.
- The toolpath engine must cut the outline with a bit of at most 2 mm by default, with four tabs of 2 x 0.5 mm, and must keep the outline cut 0.2 mm or more away from copper, reporting where that is not possible.
- The toolpath engine must drill 0.5 mm into the spoilboard and no deeper.

**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed.

**Verification.** GoogleTest with the night light and the double-sided handheld board. The board milled at the space is the stage gate. The night light's job lists four operations, with 12 holes of 0.9 mm and 30 of 1.0 mm.
