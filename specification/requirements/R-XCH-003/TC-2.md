---
id: TC-2
title: Formats, preview and bed
verifies: [C2, C4, C6]
---

Qt Test, shell.

**Given** the Prusa MK4 (250 × 210 × 220 mm) and a body 262 mm long.
**When** the sheet is opened for the body, for a flat face and for a sketch, and the quality goes from Normal to Fine.
**Then** the body offers STL, 3MF and STEP; the face and the sketch offer DXF and SVG; the count rises within 1 s; and a warning names 262 mm and 250 mm, with "Split for printing", while "Export" stays enabled.
