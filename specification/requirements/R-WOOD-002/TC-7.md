---
id: TC-7
title: A board from the library to the view
verifies: [C4, C7, C10]
---

Qt Test.

**Given** an empty Woodworking project,
**when** the card of walnut 4/4 is dropped on the view, milled to 3/4 and then to 2, and Take the board away is clicked,
**then** the board lies in sight at the origin and is no part, the list reads 1 in and 3/4 in, 2 is refused with "A board can't be milled thicker than it is", and the board is gone.
