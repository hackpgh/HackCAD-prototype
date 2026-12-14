---
id: TC-1
title: SRC-18's steps on the map
verifies: [C1, C2, C3, C5]
---

Framework: Qt Test.

**Given** a selected 240 × 105 rectangle.

**When** All the same, =r_corner, 12; Top / bottom; =r_grip, 30 in row B; Alt-click on the top right button, 4; then the top right button is dragged onto the letter A.

**Then** the map's letters are A A / A A, then A A / B B, then A C / B B, then A A / B B.
