---
id: TC-3
title: Paper and CSV
verifies: [C5, C6, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** 30 rows, 80 rows, and a part named "=1+1".

**When** PDF and CSV are written.

**Then** the first is one page, the second repeats its headings, and the CSV cell is text.
