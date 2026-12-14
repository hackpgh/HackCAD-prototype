---
id: TC-3
title: Arc and circle
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** the points (0,0), (10,10), (20,0).

**When** an arc is made through the three points; a circle is made with its centre at (5,5) through (5,16).

**Then** the arc's centre is (10,0) and its radius 10; the circle's radius is 11.
