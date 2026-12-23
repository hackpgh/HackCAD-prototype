---
id: UC-EXPORT-03.CR-1
target: UC-EXPORT-03
kind: correction
version: pending
date: 2026-12-23
issue: "#52"
summary: "as built (#52): 3MF is enabled; One file per body and Units are fixed for 3MF; Open with proposes the printer's slicer and decides the 3MF form; the slicer-missing note names the folder; the 3MF notes (S10); Export 3MF on the Print tab; R-XCH-004 C7 (slots over 16), R-XCH-005 C7 (plates out of date); read back without lib3mf"
pins: [definition@0.11.2]
from: 8dde027f0274
to: 7d462fc308ae
---

## Clauses

@ X2 edit
~ [-S2-]{+S1+} — a body has no slot{+ of its own while others have one+} → it uses slot 1 and the sheet says so{+ before the export (DLG-EXPORT-01 S10); a body in slot 1 counts as one without a slot of its own+}
@ O1 edit
~ One .3mf file beside the project, open in the [-slicer.-]{+slicer; for PrusaSlicer one file per plate.+}

## Files

(none)
