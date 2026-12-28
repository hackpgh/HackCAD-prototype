---
id: TC-4
title: Words, numbers and an open shape
verifies: [C8]
---

Qt Test.

**Given** the Inlay panel with the star, and with an outline open by 0.05 in,
**when** the choices are read and the radius hovered,
**then** they read "Tight (glue-in) · 0.002 in", "Standard · 0.005 in" and "Loose · 0.010 in"; a picture of the bit appears; and the open outline shows "The shape is not closed" with OK disabled.

Automated: shell test `viewport_inlay_test`, `fitsBitAndPreview` and `anOpenShapeIsRefused`.
