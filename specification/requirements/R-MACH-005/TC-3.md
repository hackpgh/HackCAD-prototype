---
id: TC-3
title: Counterbore
verifies: [C2, C3, C6, C7]
---

GoogleTest for geometry, Qt Test for the mark.

**Given** an M6 socket head screw (head height 6 mm) and plates of 20 mm and 6.5 mm,
**when** a counterbored hole is made in both, and its diameter then typed as 12 in the first,
**then** the first has a recess 6 deep with the library's diameter, and after typing shows 12 and "own size"; the second is refused, naming 1 mm.
