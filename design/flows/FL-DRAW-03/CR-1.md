---
id: FL-DRAW-03.CR-1
target: FL-DRAW-03
kind: correction
version: pending
date: 2026-12-28
issue: "#87"
summary: "as built (#87): the tools Finish symbol and Tolerance on a sheet, another finish value, Remove mark, repairs of lost faces and datums, and tolerances in the note of the PDF options"
pins: [definition@0.12.3]
from: 0907b012b843
to: 4d6e73dd908e
---

## Clauses

@ N6 edit
~ action "The member [-selects-]{+clicks Tolerance,+} a face and [-clicks-]{+Use+} [-Tolerance-]{+as+} [-▸ Datum,-]{+datum,+} then [-a-]{+the+} bore [-and…"-]{+and Position"+} → N7
@ N11 replace
- end "the panel asks for a datum face first"
+ end "the panel asks to click the faces to measure from; each gets a letter"

## Files

(none)
