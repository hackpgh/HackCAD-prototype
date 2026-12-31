---
id: DLG-MOTION-02.CR-3
target: DLG-MOTION-02
kind: correction
version: pending
date: 2026-12-30
issue: "#110"
summary: "As built: 0 stands for no slot given (#110)"
pins: [definition@0.12.4]
from: e0ffaf3d1fe3
to: 53f1fcac4413
---

## Clauses

@ E8 edit
~ Idler slot ± | closed loop | How far the idler can be moved to each side; a loop that needs more is refused. [-Empty:-]{+0 stands for no slot given, and then+} nothing is refused

## Files

(none)
