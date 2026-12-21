---
id: FL-MODEL-03
title: Edit an earlier step
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-HIST-4, F-HIST-5]
realizes: [UC-MODEL-03, UC-MODEL-04]
source: [SRC-16#p28, SRC-16#p29, SRC-28#p8]
hash: 67d713808973
pins: [definition@0.10.2, design@0.15.10]
---

N1: start "Step opened from the bar, a face or Split view" [SCR-MODEL-02] → N2
N2: action "Amber banner: Editing step N of M" [SCR-MODEL-04] → N3
N3: decision "Is it a sketch that feeds later steps?" → N4 "yes" | N8 "no"
N4: action "Finished part shown; Used by strip" [SCR-MODEL-04] → N5
N5: decision "Did the last rebuild take longer than 1 s?" → N6 "no" | N7 "yes"
N6: action "Rebuild about 150 ms after the drag pauses" → N9
N7: action "Rebuild on release; hint bar says so" → N9
N8: action "The step's panel opens with a live ghost" → N9
N9: decision "Did a later step break?" → N10 "yes" | N11 "no"
N10: action "Its chip turns red with the reason; the edit is kept" → N11
N11: action "Finish sketch or OK, then Back to latest" → N12
N12: end "End of the history; banner gone"
