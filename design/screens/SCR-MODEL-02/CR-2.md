---
id: SCR-MODEL-02.CR-2
target: SCR-MODEL-02
kind: correction
version: 0.8.19
date: 2026-12-17
issue: "#32"
summary: "as built (#32): a step is renamed in place from its menu; Roll to end is a small arrow button after the 4 x 22 px bar, shown while rolled back"
pins: [definition@0.4.6]
from: 07b86c05be61
to: 84a06592c359
---

## Clauses

@ E1 edit
~ Step item | one per step of the active part, left to right in build order | shows the tool icon, the name ("Fillet 2") and the key value ("r_top = 12"); {+Rename in its menu (E9) puts +}a [-double-click-]{+field+} [-on-]{+over+} the [-name-]{+name,+} [-in-]{+where Enter keeps+} the [-properties-]{+new+} [-panel-]{+name,+} [-renames-]{+and+} [-it.-]{+Esc or a click elsewhere keeps the old one.+}
@ E3 edit
~ Rollback bar | vertical handle after the last built step | {+a narrow handle, 4 × 22 px; +}drag it between [-steps, or use-]{+steps;+} Roll to end [-(the-]{+is a small+} arrow [-at-]{+button+} [-its-]{+(⇥)+} [-top).-]{+just after it, shown only while the history is rolled back.+}

## Files

(none)
