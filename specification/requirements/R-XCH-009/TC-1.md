---
id: TC-1
title: True scale
verifies: [C1, C2, C3]
---

GoogleTest and a PDF parser in CI.

**Given** a Letter sheet at 1:1 with a 100 mm line, and a Tabloid sheet, sideways, at 1:4 with a 508 mm edge.
**When** both are exported into one file and parsed.
**Then** the file has two pages of 215.9 × 279.4 mm and 431.8 × 279.4 mm; the line is 100 ± 0.1 mm; the edge is 127 ± 0.1 mm; and the pages hold vector paths and no full-page image.
