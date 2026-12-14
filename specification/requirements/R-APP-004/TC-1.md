---
id: TC-1
title: Save and reopen
verifies: [C1, C2, C4]
---

GoogleTest, core.

**Given** a project in mm with the parameter `wall = 2`, a 40 × 20 × 10 mm extrude and a 2 mm shell open at the top.
**When** it is saved, unzipped for inspection, reopened, then reopened again after `cache/` is deleted, and again after one byte of a cache file is changed.
**Then** the archive holds `manifest.json` with the format version, app version and `mm`, and `document.json` with the parameter and both features; all three reopened projects serialise to the saved text; and the body's volume is 3,392 mm³ (8,000 less a 36 × 16 × 8 mm hollow) within 0.001 %.
