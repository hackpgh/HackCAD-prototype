---
id: TC-2
title: Text, style and lines
verifies: [C4, C5, C6, C7]
---

GoogleTest and a PDF parser in CI.

**Given** a sheet with the text "Ø22 H7" in its title block, two equal radii of 6 driven by the parameter `r_corner`, and a hidden edge, with the member's style set to Guided; at 1:1 and 1:4.
**When** it is exported and parsed.
**Then** every font is embedded and the text "Ø22 H7" is found; the radius label is "2X R6" and `r_corner` is not found; the print scaling preference is "none"; the hidden edge has a dash pattern; and the line widths are the same at both scales.
