---
id: DLG-EXPORT-01.CR-4
target: DLG-EXPORT-01
kind: correction
version: 0.16.12
date: 2026-12-22
issue: "#71"
summary: "as built (#71): DXF and SVG are shown disabled with a tip until a flat face is selected, then continue in DLG-EXPORT-02; PDF stays hidden"
pins: [definition@0.11.1]
from: 026475f34c08
to: b436598c8f5e
---

## Clauses

@ E2 edit
~ "Format" choice: "STL", "3MF", "STEP", "DXF", "SVG", "PDF" | the selection | only the formats valid for it; DXF and SVG continue in DLG-EXPORT-02, PDF in DLG-EXPORT-03; a format that is not built yet is disabled with "Comes in a later version", today 3MF, and [-DXF, SVG and -]PDF [-are-]{+is+} not shown until[- a face, a sketch or-] a sheet can be exported;{+ DXF and SVG are shown but disabled, with a tip that says to select a flat face or to right-click a face or a sketch ▸ Export for cutting, until a flat face is selected;+} with "STEP" a second choice stands beside it, "AP242" at first or "AP214"

## Files

(none)
