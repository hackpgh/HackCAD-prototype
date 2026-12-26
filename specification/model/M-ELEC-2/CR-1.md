---
id: M-ELEC-2.CR-1
target: M-ELEC-2
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Layouts as stored (#354)
from: 6c0fc8873fd4
to: d163238a73eb
---

## Clauses

@ F2 edit
~ [-kind:-]{+type:+} enum — [-milled,-]{+breadboard-full, breadboard-half, breadboard-mini,+} perfboard, stripboard, [-buspattern,-]{+buspattern+} [-breadboard,-]{+or milled;+} linked [-or-]{+and+} measured{+ boards are to come+}
@ F5 edit
~ placements: list<Placement> — [-part,-]{+part+} [-position,-]{+designator,+} [-rotation,-]{+the+} [-side-]{+hole of each pin+} and [-locked flag-]{+rotation+}
@ F7 edit
~ wires: list<BoardWire> · optional — {+from +}hole to hole,{+ with the holes it bends over,+} flat or flexible, [-also-]{+colour+} [-jumpers-]{+and net+}
@ F12 insert after F11
+ size: map — columns and rows of a proto board, or width and height of a milled one
@ F13 insert after F12
+ netlist: string — the ID of the project's netlist

## Files

(none)
