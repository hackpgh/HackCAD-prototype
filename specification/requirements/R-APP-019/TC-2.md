---
id: TC-2
title: Data only, all or nothing, no downgrade
verifies: [C3, C4, C5]
---

GoogleTest.

**Given** correctly signed packages: one with `run.sh`, one with a link to `/etc/passwd`, one whose installation is interrupted after half the files, and version 0.9.
**When** each is installed over 1.0.
**Then** the first two are refused and the file is named; after the interruption and a restart the library is complete at 1.0; and 0.9 asks for confirmation first.
