---
id: FL-MOTION-05
title: Check a lift against its spring
status: active
version: pending
rev: 1
maturity: draft
area: MOTION
serves: [F-MOT-4]
realizes: [UC-MOTION-05]
hash: 4a606af521a3
pins: [definition@0.12.4]
refs: [DLG-MOTION-06]
---

N1: start "The member inserts two of Lift-top mechanism, spring assist in Assembly" [DLG-MOTION-06] → N2
N2: action "The member joins each mechanism to the frame and to the panel; the mounting rules are shown" [DLG-MOTION-06] → N3
N3: action "The member reads the weight bar, which is amber: 10.2 lb against 14 to 22 lb" → N4
N4: decision "the panel has no material?" → N9 "yes" | N11 "no"
N5: action "The member clicks Use Lift-top mechanism, light-duty; both are replaced, and the result is green" → N13
N6: decision "no model in the library suits?" → N10 "yes" | N5 "no"
N7: action "The member drags the panel up and checks the clearance" → N8
N8: end "The chosen mechanism is in the assembly and on the BOM"
N9: end "No colour: 'Weight unknown', 'Set a material for Lift panel.'"
N10: end "the bar stays as it is, and the dialog says what range to look for"
N11: decision "the range is stated for a pair and one is in use?" → N12 "yes" | N6 "no"
N12: end "No colour: 'Not clear', and the panel says that one is missing"
N13: decision "the other model has another mounting pattern?" → N14 "yes" | N7 "no"
N14: action "The member places and joins the new mechanisms again, as the panel says" → N7
