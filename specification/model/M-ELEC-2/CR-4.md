---
id: M-ELEC-2.CR-4
target: M-ELEC-2
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): KiCad 9 and 10; what is not taken over is named; when a reload starts and waits; what a copy leaves out; Link a KiCad file works; the link is kept with the board"
from: 5fd4e4b83c66
to: b85199929c62
---

## Clauses

@ F2 edit
~ type: enum — breadboard-full, breadboard-half, breadboard-mini, perfboard, stripboard, buspattern or milled; {+a +}linked [-and-]{+board is milled with a link, a+} measured [-boards-]{+one+} [-are-]{+is+} to come
@ F4 edit
~ layers: int — 1 or 2 copper layers; one is on the [-bottom-]{+bottom; a board linked from KiCad keeps the number in its file+}
@ F11 replace
- file: string · optional — linked file entry, for a KiCad board
+ link: map · optional — of a linked board: path, format (kicad_pcb or step), SHA-256 hash and major version of the file, the last loaded board (outline, holes, parts, traces, vias), what was not taken over, what the last reload changed, and the items that are gone

## Files

(none)
