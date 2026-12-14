---
id: TC-1
title: Save and reopen
verifies: [C1, C2, C4]
---

GoogleTest, core.

**Given** a project in mm with two extrudes, 40 × 20 × 10 mm and 36 × 16 × 8 mm, under a file name with letters beyond ASCII.
**When** it is saved, unzipped for inspection, reopened, then reopened again with an entry in `cache/` that another program made, after one byte of it is changed, and after it is deleted.
**Then** the archive holds `manifest.json` with the format version, app version and `mm`, and `document.json` with both features; all reopened projects serialise to the saved text; and the volumes are 8,000 and 4,608 mm³ within 0.001 %.

Not covered yet: a parameter (R-PRM-001), a shell feature (R-FEAT-013) and a cache that HackCAD makes itself (R-HIST-001), because there are none.
