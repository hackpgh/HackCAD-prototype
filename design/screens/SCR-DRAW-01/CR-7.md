---
id: SCR-DRAW-01.CR-7
target: SCR-DRAW-01
kind: revision
version: pending
date: 2026-12-25
issue: 342
summary: "Add view, Note and the sheets' pictures described (#342, #343, #345, SRC-45)"
pins: [definition@0.11.2]
from: 8e04c07b47d0
to: 1e6da718522c
---

## Clauses

@ meta.satisfies
- [F-DRW-1.AC1, F-DRW-1.AC3, F-DRW-1.AC4, F-DRW-1.AC5, F-DRW-1.AC6, F-DRW-2.AC1, F-DRW-2.AC2, F-DRW-2.AC4, F-DRW-3.AC1, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC4]
+ [F-DRW-1.AC1, F-DRW-1.AC3, F-DRW-1.AC4, F-DRW-1.AC5, F-DRW-1.AC6, F-DRW-1.AC8, F-DRW-1.AC9, F-DRW-1.AC10, F-DRW-2.AC1, F-DRW-2.AC2, F-DRW-2.AC4, F-DRW-3.AC1, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC4]
@ meta.source
- [SRC-15#p38, SRC-16#p17, SRC-16#p18, SRC-18#p31, SRC-20#p16, SRC-20#p17]
+ [SRC-45, SRC-15#p38, SRC-16#p17, SRC-16#p18, SRC-18#p31, SRC-20#p16, SRC-20#p17]
@ I12 insert after I11
+ Add view: opens a menu with "Front", "Back", "Left", "Right", "Top", "Bottom" and "Isometric"; the outline of the chosen view follows the pointer, snaps into line with a view it belongs beside, and a click places it at the sheet's scale and chooses it; Alt places it freely; Esc ends the tool
@ I13 insert after I12
+ Note: a click on empty paper starts a text there; a click on an edge first makes an arrow to it, and the next click places the text; type in place, Enter for a new line, a click beside it or Ctrl/Cmd+Enter to finish, Esc to take it back; an empty note is not kept; double-click edits a note, a drag moves it, Delete removes it; a note whose edge is gone is amber as in S3
@ I14 insert after I13
+ a sheet's picture is brought up to date shortly after the sheet changed, without holding up the work; until the first one is ready it shows an empty sheet of the right shape

## Files

(none)
