---
id: FL-MOTION-05
title: Check a lift against its spring
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MOTION
serves: [F-MOT-4]
realizes: [UC-MOTION-05]
hash: 07fb242f3d60
pins: [definition@0.11.1]
---

N1: start "The member drags Lift-top mechanism, spring assist (pair) onto the panel" [DLG-MOTION-06] → N2
N2: action "The member snaps the base plates to the frame; the mounting rules are shown…" [DLG-MOTION-06] → N3
N3: action "The member reads the weight bar, which is amber: 10.2 lb against 14 to 22 lb" → N4
N4: decision "the panel has no material?" → N9 "yes" | N5 "no"
N5: action "The member clicks Use the light-duty mechanism, and the bar turns green" → N6
N6: decision "no model in the library suits?" → N10 "yes" | N7 "no"
N7: action "The member drags the panel up and checks the clearance" → N8
N8: end "The chosen mechanism is in the assembly and on the BOM"
N9: end "'Weight unknown. Set a material for Lift panel.'"
N10: end "the bar stays as it is, and the dialog says what range to look for"
<!-- file: prose.md -->

<!-- no newline -->
