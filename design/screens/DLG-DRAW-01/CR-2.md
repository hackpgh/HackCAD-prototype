---
id: DLG-DRAW-01.CR-2
target: DLG-DRAW-01
kind: correction
version: 0.16.11
date: 2026-12-22
issue: "#67"
summary: "as built (#67): R-DRW-001 TC-2 is made on Tabloid with a recess below, since on Letter the plate's views fit only at 1:8; SCR-DRAW-01 E2 lists sheets with their paper size and Delete sheet in a column beside the sheet, E7 also turns tangent edges and reference bodies on and off with the scales of the document's units, I3's hint; DLG-DRAW-01 S2 names the smallest scale of the units and offers Use <larger sheet>"
pins: [definition@0.11.1]
from: 4afeb5e7b702
to: 7fcc1b992c24
---

## Clauses

@ S2 edit
~ state too large: the part does not fit at the smallest scale → "Too big for Letter at [-1:100-]{+1:64+} · Try {+Tabloid", a button "Use +}Tabloid"{+ that chooses it,+} and the sheet list is [-highlighted-]{+highlighted; Create sheet is disabled+}

## Files

(none)
