---
id: TC-1
title: Outline and layers
verifies: [C1, C2, C7]
---

GoogleTest.
Given a 220 × 88 mm rectangle with radius 22 and 2 layers, then the area is 18,944.5 ± 0.1 mm² and the thickness 1.6 mm.
When the radius is 45, or a sketch with a 0.1 mm gap is used, then the result is `outline_not_valid`.
When 3 copper layers are asked for, then it is refused.
When a via is added to a one-layer board, then it is refused; on a two-layer board it joins both layers.
