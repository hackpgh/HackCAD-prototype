---
id: R-SKT-035
title: The Corners panel and the corner badges
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 35
source: [F-SKT-7.C3, F-SKT-7.AC6]
constrained_by: [A-UI-1]
requires: [R-SKT-034, R-SKT-033]
design: [SCR-SKETCH-03]
hash: 4242dbc36dbc
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show the Corners panel when a closed sketch shape with at least three corners is selected, and "Close this outline to set its corners" for an open outline.
C2: A-UI-1 MUST draw in the panel a map of the shape with one button per corner, showing its group's letter and colour, and the same letters as badges on the corners in the viewport.
C3: A-UI-1 MUST give a corner its own group on Alt-click, or on a click followed by Own value.
C4: A-UI-1 MUST put corners selected with Shift-click into the first one's group on Make equal.
C5: A-UI-1 MUST move a corner to another group when its button or badge is dropped on that group's letter.
C6: A-UI-1 MUST accept the same actions on the map and on the badges.
C7: A-UI-1 MUST colour group A blue and group B green, and show the letter wherever the colour appears.
C8: A-UI-1 MUST put the group's dimension on one corner only and show the others as equal, as R-SKT-033 describes.
C9: A-UI-1 MUST name each corner button for a screen reader with its place, group and value, and let the arrow keys move between corners.
V1: The steps of SRC-18's worked example are played on the map and again on the badges, with the same result.
<!-- file: TC-1.md -->
---
id: TC-1
title: SRC-18's steps on the map
verifies: [C1, C2, C3, C5]
---

Framework: Qt Test.

**Given** a selected 240 × 105 rectangle.

**When** All the same, =r_corner, 12; Top / bottom; =r_grip, 30 in row B; Alt-click on the top right button, 4; then the top right button is dragged onto the letter A.

**Then** the map's letters are A A / A A, then A A / B B, then A C / B B, then A A / B B.
<!-- file: TC-2.md -->
---
id: TC-2
title: The same on the badges
verifies: [C4, C5, C6]
---

Framework: Qt Test.

**Given** the same rectangle with Each its own at 5.

**When** in the viewport the two top badges are Shift-clicked and Make equal is chosen; then the bottom left badge is dragged onto the bottom right one.

**Then** the top corners share one letter and the bottom corners another, on the map as well.
<!-- file: TC-3.md -->
---
id: TC-3
title: One size per group
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** groups A (r_corner = 12) and B (30).

**When** the panel and the viewport are read.

**Then** A is blue and B green, each with its letter; there is one "r_corner = R12" and one "= A" tag, one "R30" and one "= B" tag.
<!-- file: TC-4.md -->
---
id: TC-4
title: Open outlines and circles
verifies: [C1]
---

Framework: Qt Test.

**Given** three lines that do not close, and a circle.

**When** each is selected.

**Then** the first shows "Close this outline to set its corners", and the second shows no Corners panel.
<!-- file: TC-5.md -->
---
id: TC-5
title: With the keyboard
verifies: [C9]
---

Framework: Qt Test.

**Given** the rectangle with the top right corner as group C at 4.

**When** the map has focus and the arrow keys move to the top right corner.

**Then** its accessible name is "Top right corner, group C, 4 mm".
<!-- file: prose.md -->
**Requirement.** Selecting a closed shape opens the Corners panel. It shows a small map of the shape with one button per corner, carrying the letter and colour of its group: A is blue and B is green. The corners in the viewport carry the same letters, and everything below works on both.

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
