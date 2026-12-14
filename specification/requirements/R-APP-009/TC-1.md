---
id: TC-1
title: Formatting
verifies: [C2, C3, C4]
---

GoogleTest, core.

**Given** the lengths 34.925 mm, 18.25625 mm, 25 mm, 12.7 mm and 10.126 mm.
**When** each is formatted as fractions, as decimal inches, in mm, and in mm for machining.
**Then** the fractions are `1 3/8`, `23/32`, `31/32` (rounded), `1/2` and `13/32` (rounded); the decimals are `1.375`, `0.719` (rounded), `0.984` (rounded), `0.500` and `0.399` (rounded); 10.126 mm gives `10.13` (rounded) and `10.126` for machining; 25 mm gives `25`.
