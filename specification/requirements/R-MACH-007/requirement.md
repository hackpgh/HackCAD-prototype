---
id: R-MACH-007
title: Pattern linked to the finished part, in three states
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 7
source: [F-MACH-5.C1, F-MACH-5.C2, F-MACH-5.AC1, F-MACH-5.AC2, F-MACH-5.AC7]
constrained_by: [A-EVAL-1, A-DOC-1, A-UI-1, A-REND-1, M-FEAT-1]
design: [SCR-MACH-05.E1, SCR-MACH-05.E2, SCR-MACH-05.S1, SCR-MACH-05.S2, SCR-MACH-05.I1, SCR-MACH-05.I3, SCR-MACH-05.A1]
requires: [R-MACH-006, R-FAB-001]
hash: 75e6cd09354e
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST make from a finished body, a metal, a mould and a flat parting face a pattern body, with the pull direction square to the parting face and away from the body's inside.
C2: A-EVAL-1 MUST evaluate the pattern from the finished body in this fixed order: holes filled, machining allowance, draft, shrink; and the as-cast body in the same way without shrink.
C3: A-EVAL-1 MUST recompute both when the finished body changes, and never change the finished body.
C4: A-DOC-1 MUST give the pattern the process print and the finished part the process cast, and keep the casting steps as one group in the history.
C5: A-DOC-1 MUST refuse every command that edits the geometry of the pattern or the as-cast body, with "Change the finished part; the pattern follows".
C6: A-UI-1 MUST show the switch Finished, Pattern and As-cast on a cast part, and a way to Finished with each refusal.
C7: A-REND-1 MUST draw each state in its own colour with its name in the view, and the two derived ones also with different hatching.
C8: A-EVAL-1 MUST refuse a parting face that is not flat.
V1: The finished part never changes, both derived bodies follow it, and no edit reaches them.
