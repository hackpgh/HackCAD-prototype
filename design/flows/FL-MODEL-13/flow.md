---
id: FL-MODEL-13
title: Step through a part's history
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MODEL
serves: [F-VIEW-1]
realizes: [UC-MODEL-14]
hash: ae39a386955f
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "The member clicks a step in the history bar (SCR-MODEL-02.E1), or moves to it…" [SCR-MODEL-02] → N2
N2: action "The history rolls back to the step and its shape shows (SCR-MODEL-02.I1)" [SCR-MODEL-02] → N3
N3: action "The view glides, in about a fifth of a second, until what the step drew or…" [SCR-SHELL-06] → N4
N4: decision "what the step drew or changed is already near the middle and inside the view…?" → N12 "yes" | N5 "no"
N5: decision "it is too large to fit with room around it?" → N13 "yes" | N6 "no"
N6: decision "the system asks for less motion?" → N14 "yes" | N7 "no"
N7: decision "the member starts turning or moving the view during the glide?" → N15 "yes" | N8 "no"
N8: decision "the member turned the automatic move off (DLG-SHELL-03.E7)?" → N16 "yes" | N9 "no"
N9: action "The member clicks the next step; its shape shows and the view glides to it in…" → N10
N10: decision "the step is already chosen and the member wants it centred again, or the view…?" → N17 "yes" | N11 "no"
N11: end "What the chosen step drew or changed is in the middle of the view, nothing of…"
N12: end "the view does not move"
N13: end "the view also moves back, just far enough; it never comes closer by itself"
N14: end "the view jumps there at once (SCR-SHELL-06.S3)"
N15: end "the glide stops where it is and the member's move goes on"
N16: end "the view stays where it is; Shift+F brings the step into view when wanted…"
N17: end "Shift+F, or View ▸ Bring into view, centres it even when it is near the…"
