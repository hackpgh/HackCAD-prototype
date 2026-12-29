---
id: DLG-EXPORT-03.CR-4
target: DLG-EXPORT-03
kind: correction
version: pending
date: 2026-12-28
issue: "#87"
summary: "as built (#87): the tools Finish symbol and Tolerance on a sheet, another finish value, Remove mark, repairs of lost faces and datums, and tolerances in the note of the PDF options"
pins: [definition@0.12.3]
from: 6d460ce3a245
to: 340990b0f526
---

## Clauses

@ S2 edit
~ state dimension to review: a dimension lost its [-edge-]{+edge, or a geometric tolerance its face or datum+} → amber "1 dimension needs a look", {+"3 dimensions need a look", "1 tolerance needs a look" +}or "3 dimensions{+ and tolerances+} need a look", with "Show me", which closes the dialog and selects the first of them on its sheet; exporting is still possible, without them; one whose edge only looks alike counts too

## Files

(none)
