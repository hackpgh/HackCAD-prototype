---
id: FL-WOOD-03
title: Design a turned leg and print its template
status: active
version: 0.16.7
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-5]
realizes: [UC-WOOD-03]
hash: 3c88f649b507
pins: [definition@0.11.1]
---

N1: start "The member clicks the blank's face ▸ Sketch ▸ Turning profile" [SCR-WOOD-06] → N2
N2: action "On SCR-WOOD-06 the member draws half the outline beside the centre line; the…" [SCR-WOOD-06] → N3
N3: action "The member adds diameters and stations" → N4
N4: decision "a diameter is larger than the blank?" → N10 "yes" | N5 "no"
N5: action "The member types 5 in Keep square above and clicks Revolve leg" → N6
N6: action "The member opens DLG-WOOD-02 and clicks Print" [DLG-WOOD-02] → N7
N7: action "The member reads the reminder, continues, and chooses Actual size in the…" → N8
N8: decision "the printed square does not measure 1 in?" → N11 "yes" | N9 "no"
N9: end "A leg in the model, and a paper template with stations"
N10: end "it turns red with the blank's size"
N11: end "the member prints again at actual size"
