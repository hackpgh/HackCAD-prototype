---
id: TC-6
title: A later feature on the face
verifies: [C1]
---

Framework: GoogleTest.

**Given** a box 100 × 60 × 10 with a sketch on its top face holding a 10 × 10 square at sketch position (20, 10), and the square extruded 10 mm and joined to the box.

**When** the same square is extruded again, 15 mm and joined, after the first.

**Then** the sketch origin stays (50, 30, 10), the centre of the top face as it was drawn, after either feature, and the box gains 1000 mm³ and then 1500 mm³: the second solid stands where the first one does.
