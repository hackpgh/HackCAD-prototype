---
id: FL-MOTION-05.CR-1
target: FL-MOTION-05
kind: correction
version: pending
date: 2027-01-01
issue: 114
summary: "as built (#114): two single mechanisms, one of a pair, another mounting pattern"
pins: [definition@0.12.4]
from: 07fb242f3d60
to: 4a606af521a3
---

## Clauses

@ N1 edit
~ start "The member [-drags-]{+inserts two of+} Lift-top mechanism, spring assist [-(pair)-]{+in+} [-onto the panel"-]{+Assembly"+} [DLG-MOTION-06] → N2
@ N2 edit
~ action "The member [-snaps-]{+joins+} [-the-]{+each+} [-base plates-]{+mechanism+} to the [-frame;-]{+frame and to the panel;+} the mounting rules are [-shown…"-]{+shown"+} [DLG-MOTION-06] → N3
@ N4 edit
~ decision "the panel has no material?" → N9 "yes" | [-N5-]{+N11+} "no"
@ N5 edit
~ action "The member clicks Use [-the light-duty-]{+Lift-top+} mechanism,{+ light-duty; both are replaced,+} and the [-bar-]{+result+} [-turns-]{+is+} green" → [-N6-]{+N13+}
@ N6 edit
~ decision "no model in the library suits?" → N10 "yes" | [-N7-]{+N5+} "no"
@ N9 edit
~ end [-"'Weight-]{+"No+} [-unknown.-]{+colour:+} [-Set-]{+'Weight unknown', 'Set+} a material for Lift panel.'"
@ N11 insert after N10
+ decision "the range is stated for a pair and one is in use?" → N12 "yes" | N6 "no"
@ N12 insert after N11
+ end "No colour: 'Not clear', and the panel says that one is missing"
@ N13 insert after N12
+ decision "the other model has another mounting pattern?" → N14 "yes" | N7 "no"
@ N14 insert after N13
+ action "The member places and joins the new mechanisms again, as the panel says" → N7

## Files

(none)
