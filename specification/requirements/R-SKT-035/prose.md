**Requirement.** Selecting a closed shape opens the Corners panel. It shows a small map of the shape with one button per corner, carrying the letter and colour of its group: A is blue and B is green, and further groups are orange, purple, brown and dark red. While the shape is selected and no tool is active, the corners in the viewport carry the same letters as small badges just outside them, and everything below works on both. The panel stands in the Properties above the rules.

- Alt-click a corner, or click it and choose Own value, to break it out of its group.
- Shift-click two or more corners and choose Make equal to join them to the first one's group.
- Drag a corner onto another group's letter to move it there.

Each group has one row with its type and value. Only one corner of a group shows the size; the others show that they are equal. An outline that is not closed shows "Close this outline to set its corners". Every button can be reached and read without a mouse or a view of the screen.

**Rationale.** The map answers "which corner is that?" when the shape in the viewport is turned or large. The same actions on the badges let the member keep their eyes on the part.

**Verification.** The steps of SRC-18's worked example are played on the map and again on the badges, with the same result.

- TC-1 (Qt Test): SRC-18's steps on the map.
- TC-2 (Qt Test): The same on the badges.
- TC-3 (Qt Test): One size per group.
- TC-4 (Qt Test): Open outlines and circles.
- TC-5 (Qt Test): With the keyboard.
