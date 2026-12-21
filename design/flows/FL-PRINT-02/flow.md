---
id: FL-PRINT-02
title: Choose a printer and keep the part on its bed
status: active
version: 0.16.7
rev: 0
maturity: draft
area: PRINT
serves: [F-PRT-1]
realizes: [UC-PRINT-02]
hash: e29a1ec01ecb
pins: [definition@0.11.1]
---

N1: start "The member starts a 3D print project, or clicks the printer chip" [DLG-PRINT-01] → N2
N2: action "In DLG-PRINT-01 the member picks the Prusa MK4 and clicks Use this printer" [DLG-PRINT-01] → N3
N3: decision "the gaps of this printer were measured with a test print?" → N8 "yes" | N4 "no"
N4: action "The member goes on modelling; the status bar line of SCR-PRINT-01 (E6) is…" [SCR-PRINT-01] → N5
N5: action "The member makes the plate one cell larger; the line changes as the plate…" → N6
N6: decision "the body becomes too big?" → N9 "yes" | N7 "no"
N7: end "The project records the printer; fits and checks use it"
N8: end "the member clicks Edit clearances and saves them to their printers"
N9: end "the line turns red with the excess and offers Split for printing"
