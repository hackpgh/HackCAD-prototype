---
id: TC-1
title: A hex nut from the top and the side
verifies: [C1, C3, C4, C5, C6, C8]
---

Framework: GoogleTest.

**Given** the built-in metric hex nut at M3 (5.5 mm across the flats, 2.4 mm high).

**When** its shape is made from the top, the front and the side, without inner edges.

**Then** from the top it is one polygon of 6 sides, 5.5 mm across its flats and 6.351 mm across its corners within 0.001 mm, with its centre at 0,0; from the front and the side it is a rectangle 2.4 mm high, one of them as wide as the corners and the other as wide as the flats; each has exactly three degrees of freedom and no redundant rule.
