---
id: TC-3
title: CSV
verifies: [C6]
---

GoogleTest.

**Given** a part named `Shelf, "upper"`, 23/32 × 10 × 24 1/2 in,
**when** saved as CSV and read by a standard CSV reader,
**then** there is a header and one row with that exact name, length `24 1/2` and 24.5, and thickness `23/32` and 0.719 (rounded).
