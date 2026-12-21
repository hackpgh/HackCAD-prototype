---
id: FL-MODEL-09
title: Run a profile around edges
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MODEL
serves: [F-FEAT-9, F-FEAT-1]
realizes: [UC-MODEL-10]
hash: d8dc5a323feb
pins: [definition@0.11.1]
---

N1: start "The member clicks Edge profile, or Sweep, Revolve or Loft" [SCR-MODEL-12] → N2
N2: action "The member picks the profile, then the edges (SCR-MODEL-12); the ghost runs…" [SCR-MODEL-12] → N3
N3: decision "the profile does not touch the first edge?" → N9 "yes" | N4 "no"
N4: action "The member sets Operation to Cut, Join or New body, and a Fit if the shape…" → N5
N5: decision "an inside corner is tighter than the profile?" → N10 "yes" | N6 "no"
N6: action "The member presses Enter" → N7
N7: action "For a free path, an axis or a second profile, the member uses Sweep, Revolve…" [SCR-MODEL-13] → N8
N8: end "The edges carry the profile; redrawing it changes every place where it is used"
N9: end "HackCAD moves it to the edge and shows the point used for the alignment"
N10: end "red ghost at that corner, 'Profile too wide for this corner'"
