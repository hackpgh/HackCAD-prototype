---
id: FL-MACH-02
title: A plate with toleranced holes
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-1, F-MACH-2, F-MACH-3, F-MACH-4]
realizes: [UC-MACH-01]
hash: 26e7dde6c3b3
pins: [definition@0.12.4, design@0.17.4]
---

N1: start "The member opens the Metal stock shelf" [SCR-MACH-01] → N2
N2: action "On SCR-MACH-01 the member drags in a plate and types its length" [SCR-MACH-01] → N3
N3: action "The member presses H; on SCR-MACH-03 picks Tapped, M5 × 0.8 and clicks four…" [SCR-MACH-03] → N4
N4: decision "the drill would come out of the other side?" → N10 "yes" | N5 "no"
N5: action "The member selects a bore; on SCR-MACH-02 picks Press or H7 and reads the…" [SCR-MACH-02] → N6
N6: decision "the bore is larger than 120 mm?" → N11 "yes" | N7 "no"
N7: action "On SCR-MACH-04 the member marks the faces that will be machined" [SCR-MACH-04] → N8
N8: action "The member makes the shop drawing" → N9
N9: end "A part with stock, threads, limits and machined faces, all of which the…"
N10: end "the panel offers a through hole"
N11: end "the member types limits instead"
