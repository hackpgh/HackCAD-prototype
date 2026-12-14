---
id: TC-1
title: Both KiCad versions
verifies: [C1, C2, C4]
---

GoogleTest.
Given sample boards saved by each of the two supported major versions with a 220 × 88 mm outline, 4 mounting holes, 12 footprints (2 on the bottom) and a USB-C connector J1 at the edge, when they are read, then outline, holes and footprint positions match the values written in the test to within 0.01 mm, 2 footprints are on the bottom, and J1 is a port.
Given the same file with a version number of an older major, then the result is `kicad_version_not_supported` and names it.
