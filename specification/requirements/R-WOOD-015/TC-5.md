---
id: TC-5
title: A drawing as the shape
verifies: [C9]
---

GoogleTest and Qt Test.

**Given** an SVG drawing with one closed square, and one with an open outline,
**when** each is put on a panel as an inlay, the first 50 mm wide with the Standard fit,
**then** the first gives an insert 49.746 mm wide in the middle of the panel, and the second is refused with "The shape is not closed."

Automated: core test `Inlay.takes_its_shape_from_a_drawing`; shell test `viewport_inlay_test`, `aDroppedDrawing`.
