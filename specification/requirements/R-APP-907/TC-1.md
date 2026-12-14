---
id: TC-1
title: Tolerance decides pass or fail
verifies: [C2, C3]
---

**Given** a 1440 × 900 baseline (1,296,000 pixels) and copies with 1,296 pixels changed by 20, with 1,297 pixels changed by 20, with every pixel changed by 8, and one sized 1440 × 899 (Qt Test of the compare function).
**When** each copy is compared with the baseline.
**Then** the first and third pass, the second fails with `0.1%`, and the fourth fails naming both sizes.
