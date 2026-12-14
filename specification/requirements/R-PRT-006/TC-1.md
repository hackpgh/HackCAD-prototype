---
id: TC-1
title: Recommendation for simple solids
verifies: [C1, C2, C4]
---

GoogleTest, printer Prusa MK4.

**Given** (a) a 60 × 40 × 20 box, (b) a T-shaped extrusion with a 60 × 10 bar on a 10 × 40 stem, 30 deep,
**when** candidates are computed,
**then** (a) gives three, the recommended one with 2400 mm² of contact, height 20 and support 0; (b) recommends a T-shaped end face down, height 30, support 0, and lists the stem-down one (if stable) with support 1500 mm² ± 1 %.
