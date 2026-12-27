---
id: TC-7
title: Fractions and decimals
verifies: [C12]
---

GoogleTest and Qt Test. Automated: core test `stock.sizes_are_written_as_fractions_only_when_they_are_ones`; shell test `stock_shelf_test.aCardShowsTheTrueSize` and `theProjectStock`.

**Given** the lengths 23/32 in, 0.71 in, 1 1/2 in and 18 mm,
**when** they are written for a project in inch fractions, and the last for one in mm,
**then** they read "23/32 in", "0.71 in", "1 1/2 in" and "18 mm".
