---
id: FL-CAM-03
title: Set up and simulate a two-sided job
status: active
version: 0.16.7
rev: 0
maturity: draft
area: CAM
serves: [F-CAM-1, F-CAM-2, F-CAM-3, F-CAM-4]
realizes: [UC-CAM-01]
hash: 9045890fd4d9
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "The member clicks the CAM tab, or selects a face in Model and switches to CAM" [SCR-CAM-01] → N2
N2: action "The empty CAM workspace (SCR-CAM-01) offers Job setup; the member clicks it" [SCR-CAM-01] → N3
N3: action "In Job setup (DLG-CAM-01) the member picks the machine, the stock and the…" [DLG-CAM-01] → N4
N4: decision "the blank is larger than the machine's travel?" → N15 "yes" | N5 "no"
N5: action "Setup A appears with one operation per machining feature; the member opens…" [SCR-CAM-02] → N6
N6: decision "the space has no suitable bit?" → N16 "yes" | N7 "no"
N7: action "The member clicks Add setup and chooses On X axis (DLG-CAM-02), watches the…" [DLG-CAM-02] → N8
N8: decision "a pin hole does not return to its place?" → N17 "yes" | N9 "no"
N9: decision "the member uses other CAM software?" → N18 "yes" | N10 "no"
N10: action "The member clicks Simulate and watches the cut (SCR-CAM-03)" [SCR-CAM-03] → N11
N11: decision "the simulation has findings?" → N19 "yes" | N12 "no"
N12: action "The panel reads 0 warnings for both setups, and Post G-code becomes available" → N13
N13: decision "the model is edited afterwards?" → N20 "yes" | N14 "no"
N14: end "A job with two setups, a current clean simulation and a run time for each is…"
N15: end "the size line turns red with both sizes, and Create job is unavailable"
N16: end "an amber card offers the substitute with its consequence, or Add bit"
N17: end "the check names the pin and the distance, and offers Put pins on the axis"
N18: end "Export side saves DXF or SVG for the chosen setup"
N19: end "each is listed; clicking one jumps to the move and selects the operation"
N20: end "toolpaths refresh, the result is marked out of date, and Simulate is offered…"
