---
id: TC-1
title: Tolerance decides pass or fail
verifies: [C2, C3]
---

**Given** a 1440 × 900 baseline (1,296,000 pixels) and copies with 1,296 pixels changed by 20 along the top row, with 1,297 such pixels, with every pixel changed by 8, with 64 and with 65 pixels changed by 30 in one 16 × 16 area, and one sized 1440 × 899 (Qt Test of the compare function).
**When** each copy is compared with the baseline.
**Then** the first, third and fifth pass, the second fails with `0.1%`, the sixth fails naming the 32 × 32 square, and the last fails naming both sizes.
