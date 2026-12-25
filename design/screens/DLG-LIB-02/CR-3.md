---
id: DLG-LIB-02.CR-3
target: DLG-LIB-02
kind: correction
version: pending
date: 2026-12-24
issue: "#60"
summary: "as built (#60): the member's own samples stay while the space is offline, as they are on this computer; publishing goes on beside the window"
pins: [definition@0.11.2]
from: d45a3f88c5ea
to: 270ec869a2d2
---

## Clauses

@ E5 replace
- Publish | button | —
+ Publish | button | "Publishing…" while the sample is written; the dialog can be closed meanwhile, and a refusal says why.

## Files

(none)
