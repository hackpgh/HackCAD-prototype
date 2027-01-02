---
requirement: R-CAM-035
title: Isolation cuts around copper
status: implemented
version: 0.2.0
date: 2027-01-02
issue: 445
---

# R-CAM-035 — Isolation cuts around copper

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2027-01-02 | implemented | #445 | stretched lines, lines as wide as the screen says and style sheets in other files refuse a copper layer; hidden things, texts and DXF colours are named | [Milling a circuit board](../narrative/architecture/board-milling.md) |
| 0.2.0 | 2027-01-02 | implemented | #443 | Copper of nothing but closed lines: the file is named with the width and a place, and with one width of up to 0.5 mm the member chooses traces or edges of copper; the board keeps the choice | [Milling a circuit board](../narrative/architecture/board-milling.md) |
| 0.2.0 | 2026-12-31 | implemented | #125 | Copper comes from files or from a board of the project, and both give the same paths | [Milling a circuit board](../narrative/architecture/board-milling.md) |
| 0.2.0 | 2026-12-31 | implemented | #100 | Corrected after a second review: white over copper is found in every spelling, several colours in a copper file are named, style rules, colours and damaged paths that are not understood refuse the copper layer, and a side whose copper no hole meets is said; some rarer cases are still silent (#445) | [Milling a circuit board](../narrative/architecture/board-milling.md) |
| 0.2.0 | 2026-12-31 | implemented | #100 | Corrected after a review: shapes in a file that are not read as drawn are named, or the copper layer is refused; SOLID, TRACE and SVG dots are copper; white over copper is refused; a bottom that fits both ways and a zero beside the copper are said, one side is shown as seen from above, and the panels say what a calculation cannot know and that the dust is harmful; an SVG contour with a wide line is still read as a trace (#443) | [Milling a circuit board](../narrative/architecture/board-milling.md) |
| 0.2.0 | 2026-12-31 | implemented | #100 | Copper from SVG or DXF files is cut free with a V-bit in several passes; gaps between nets that the bit cannot enter are marked, listed and block posting, with a finer bit or a smaller depth on offer; the simulation checks the moves against the copper again; a board drawn in HackCAD follows with #125, no height map yet, no machine has cut one | [Milling a circuit board](../narrative/architecture/board-milling.md) |
