---
id: FL-MODEL-07
title: Hollow a body or make a two-part case
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MODEL
serves: [F-FEAT-4, F-FEAT-7, F-FEAT-12 (S5)]
realizes: [UC-MODEL-07]
hash: f643bdbc52bb
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "The member clicks Shell, Draft, Split or Two-part enclosure" [SCR-MODEL-07] → N2
N2: action "For Shell, the member clicks the faces to leave open and types the wall…" [SCR-MODEL-07] → N3
N3: decision "two layers are wanted?" → N11 "yes" | N4 "no"
N4: decision "the wall is too thick?" → N12 "yes" | N5 "no"
N5: action "For Draft, the member picks the walls, the angle and the pull direction" → N6
N6: action "For Split, the member picks the body and the plane, and chooses pins…" [SCR-MODEL-10] → N7
N7: decision "the plane misses the body?" → N13 "yes" | N8 "no"
N8: action "For Two-part enclosure, the member types Wall, Split at and Lip clearance in…" → N9
N9: action "For halves that are already split, the member clicks Lip and picks the two…" → N10
N10: end "The steps are in the history; the two-part enclosure is one group whose parts…"
N11: end "Layers '2: outer + liner' adds Gap, Liner and Ribs"
N12: end "red ghost, 'Wall too thick here · Try 2.4 mm', with the thin place marked"
N13: end "'The plane does not cross this body'"
