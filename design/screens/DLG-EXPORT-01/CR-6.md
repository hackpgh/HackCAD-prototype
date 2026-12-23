---
id: DLG-EXPORT-01.CR-6
target: DLG-EXPORT-01
kind: correction
version: pending
date: 2026-12-23
issue: "#52"
summary: "as built (#52): S10 notes count their bodies, as every message with a form for several does (R-APP-027 C2)"
pins: [definition@0.11.2]
from: b9d02d4c5f6b
to: 7239f6cae1dc
---

## Clauses

@ S10 edit
~ state 3MF notes: 3MF, and the file differs from what the Print tab shows → one line each, such as "Front has no slot of its own, so it is printed from slot 1." when other bodies have slots of their own, "Pin is on no plate, so it is left out. Pack the plates again on the Print tab.", "The plates are out of date, so the {+4 +}bodies lie side by side. Pack them again on the Print tab to use them." and "Shell uses slot 20, but slicers know 16 slots: its faces in slots over 16 keep the body's [-slot."-]{+slot."; a note that names several bodies counts them first, such as "These 2 bodies are on no plate, so they are left out: Pin and Wing. Pack the plates again on the Print tab."+}

## Files

(none)
