---
id: M-BODY-1.CR-1
target: M-BODY-1
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Print settings of a body as stored (#354)
from: e1bde3ce945e
to: 02f53fbbfefe
---

## Clauses

@ F4 edit
~ filamentSlot: int · optional — slot on the printer, starting at [-1-]{+1; kept with the project's print settings, not with the shape+}
@ F5 edit
~ [-faceColours:-]{+faceSlots:+} [-map-]{+list+} · optional — persistent face [-name-]{+names+} [-to-]{+with+} [-colour-]{+their+} [-and-]{+slot,+} [-slot-]{+kept as F4+}
@ F8 insert after F7
+ quantity: int · optional — copies to print, 1 when absent
@ F9 insert after F8
+ process: string · optional — how the body is made, when the member chose it on the Print tab
@ F10 insert after F9
+ down: direction · optional — the side chosen to lie on the bed

## Files

(none)
