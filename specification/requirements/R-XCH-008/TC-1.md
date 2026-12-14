---
id: TC-1
title: Formats, units and size
verifies: [C1, C2, C3]
---

GoogleTest, core; the question is checked with Qt Test.

**Given** a 25.4-unit cube as binary STL, ASCII STL and OBJ, and as 3MF in inches with the size 1.
**When** each is imported, the first as millimetres and as inches; and a mesh of 2.1 million triangles is tried.
**Then** the first measures 25.4 mm or 645.16 mm, and the question showed that size; the 3MF cube measures 25.4 mm without a question; each is a reference body; and the last is refused with its size and the limit.
