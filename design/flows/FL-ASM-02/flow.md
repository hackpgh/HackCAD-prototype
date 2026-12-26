---
id: FL-ASM-02
title: Build and check a large assembly
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ASM
serves: [F-ASM-1, F-ASM-3]
realizes: [UC-ASM-02]
hash: ea554f460056
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "The member clicks New sub-assembly in the Assembly workspace" [SCR-ASM-01] → N2
N2: action "The member names the group Gantry and drags in the side plate twice, turning…" [SCR-ASM-01] → N3
N3: decision "the group would contain itself?" → N11 "yes" | N4 "no"
N4: action "The member joins the beam with Fixed joints and the whole group to the rails…" → N5
N5: action "The member folds the group; it is drawn in simplified form while other work…" → N6
N6: action "The member clicks Explode and drags the slider to see the build order…" [SCR-ASM-02] → N7
N7: action "The member clicks Interference and reads the overlaps and the tightest gap" → N8
N8: decision "parts overlap?" → N12 "yes" | N9 "no"
N9: decision "an overlap is a press fit?" → N13 "yes" | N10 "no"
N10: end "The sub-assembly is stored; interference results are shown with the time they…"
N11: end "'Gantry is already inside this group' and the drag is cancelled"
N12: end "each pair is listed with the volume, and clicking one shows the overlap in…"
N13: end "it is listed under Intended fits, not as a problem"
