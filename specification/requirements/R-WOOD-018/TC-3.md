---
id: TC-3
title: Can be sawn, and repeats
verifies: [C3, C4, C7]
---

GoogleTest.

**Given** 60 parts with sizes between 4 and 30 in from a fixed seed, ten of them round,
**when** laid out twice,
**then** both layouts are equal, each was found within 5 s on the CI reference machine, every sheet can be split into its parts by cuts from edge to edge, three cuts are numbered, and no more sheets are used than 1.4 times the total area of the parts' rectangles divided by the area of a sheet, rounded up.
