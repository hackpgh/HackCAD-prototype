**Requirement.** The board is held by its blank until the last cut. Copper is isolated first, then holes are drilled from small to large, and the outline comes last.

- The toolpath engine must order a single-sided board as isolation, one drilling operation per hole size from the smallest up, and the outline with tabs.
- The toolpath engine must order a double-sided board as pin holes and top isolation in setup A, and bottom isolation, drilling and the outline in setup B, flipped on X by default.
- The toolpath engine must turn the bottom copper over to match the flip, so that the pads of both sides are concentric with their holes within 0.05 mm.
- The toolpath engine must drill with an owned drill within 0.05 mm of the hole's size, or mark the operation "needs a bit" and name the nearest one.
- The toolpath engine must cut the outline with a bit of at most 2 mm by default, with four tabs of 2 x 0.5 mm, and must keep the outline cut 0.2 mm or more away from copper, reporting where that is not possible.
- The toolpath engine must drill 0.5 mm into the spoilboard and no deeper.
- The toolpath engine must turn a board with copper on the bottom alone over for its one setup, and order it like a single-sided board.
- The toolpath engine must name a hole that cuts more than 0.02 mm into copper that is not its own pad, with its place, and treat it as a finding that blocks posting.
- The toolpath engine must name every hole that has no copper on either side, with its place, and must not block the job for it: a hole for a screw is right that way, a hole for the leg of a part is not.
- The toolpath engine must say for a board with copper on both sides and holes that the holes are not plated, so that the sides have to be joined by hand.
- The toolpath engine must cut an opening inside the board after the holes and before the outline, with tabs of the same size as those of the outline, so that the piece inside does not come loose under the bit.
- The toolpath engine must lower the number of tabs that nobody typed to what finds room, and must name with its place a piece that is left without tabs.
- The toolpath engine must name every hole, opening and outline that does not go through the board, before the files are written.
- The toolpath engine must hold back holes, openings and the outline of a board with copper when it cannot be worked out where the copper lies, for example after the body of the board was changed in Model.

**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts of the test board are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Openings got no tabs and came before the holes until #125 (#441). A hole drawn as a wide ring is read at the middle of its line (#442). A hole that stays blind is named and not refused, as a member may want it. Until a review (#125), a small opening blocked the whole job because its four tabs did not fit. No board has been milled yet.

**Verification.** GoogleTest with a board of the night light's size and the double-sided handheld board. The board milled at the space is the stage gate. A board with 12 holes of 0.9 mm and 30 of 1.0 mm gives a job of four operations; the night light as built has three hole sizes (R-ELEC-016).
