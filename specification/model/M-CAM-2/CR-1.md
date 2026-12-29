---
id: M-CAM-2.CR-1
target: M-CAM-2
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
from: 520ce07cf90c
to: fc52d950b823
---

## Clauses

@ F3 replace
- stockSize: Size — from a stock item, or the part plus a margin
+ blank: map — its kind and what the kind needs: a margin around the part; an item of the stock library with the length and width of the piece; or a body. Its size is worked out
@ F5 replace
- setup.side: enum — top or bottom, with the flip axis
+ setup.flip: enum — none, x or y: about which axis the blank is turned over; the side that is up follows from it
@ F6 replace
- setup.zero: Point — the work zero on the stock
+ zero: map — the work zero of the job: top or bottom with one of nine places, or a picked point on the surface of the stock
@ F7 edit
~ setup.pins: [-list<Point> · optional-]{+list<Pin>+} — registration pins [-on-]{+with+} [-the-]{+position+} [-flip-]{+and+} [-axis-]{+diameter; empty when there are none+}
@ F9 edit
~ operation.type: enum — {+face, +}pocket, [-profile,-]{+contour,+} drill,{+ peck_drill, spot, bore, tap,+} countersink, engrave, [-vcarve,-]{+v_carve,+} [-facing,-]{+relief_rough,+} [-reliefrough,-]{+relief_finish,+} [-relieffinish-]{+isolation+} or [-isolation-]{+outline+}
@ F10 edit
~ operation.geometry: list<PersistentRef> — [-faces,-]{+faces+} [-edges,-]{+and+} [-features,-]{+edges of the body that is cut;+} board layers [-or-]{+and+} a height field{+ come with their operations+}
@ F13 insert after F11
+ operation.on: bool — an operation that is off stays in the list and is not cut
@ F14 insert after F13
+ operation.tool: string · optional — empty while no bit is chosen
@ R1 replace
- machine: → M-CAM-1 (1) — where it runs
+ machine: → M-CAM-1 (1) — where it runs, by ID, with the name kept beside it for a computer without that machine
@ R4 edit
~ [-part:-]{+body:+} → M-PART-1 [-(0..*)-]{+(1)+} — [-what-]{+the body that+} is [-made-]{+cut+}
@ I1 edit
~ An operation MUST belong to exactly one setup and use [-exactly-]{+at most+} one {+tool; one without a +}tool{+ is not cut+}

## Files

(none)
