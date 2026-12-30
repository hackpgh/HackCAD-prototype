---
id: TC-5
title: Numbers that cannot be kept
verifies: [C6, C9]
---

GoogleTest.

**Given** SVG and DXF files whose curves have control points, weights or sizes that are not finite or are too large, and 800 variants of two good files in which a fixed seed replaces numbers by absurd ones.

**When** each is read.

**Then** each file of the first kind is refused with "This file has numbers that are too large to be a drawing.", and each variant is refused with a reason or can be read again from what the project keeps. A number that is as good as 0 is no reason to refuse a file.

Automated: core tests `Drawing.numbers_that_are_not_finite_are_refused` and `Drawing.absurd_numbers_are_refused_or_can_be_read_back`.
