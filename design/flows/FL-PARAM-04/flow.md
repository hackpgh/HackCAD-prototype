---
id: FL-PARAM-04
title: Build and export a family of sizes
status: active
version: 0.17.1
rev: 1
maturity: draft
area: PARAM
serves: [F-PRM-3]
realizes: [UC-PARAM-04]
hash: 973b27004eff
pins: [definition@0.12.1]
refs: [DLG-PARAM-04, SCR-PARAM-03]
---

N1: start "The member clicks Parameters ▸ Variants" [SCR-PARAM-03] → N2
N2: action "Tick the parameters that vary; each becomes a column (SCR-PARAM-03)" [SCR-PARAM-03] → N3
N3: action "Add a row per variant: a name, its values and a quantity. A thumbnail appears…" → N4
N4: action "Click a row. The model changes to those sizes" → N5
N5: action "Click Show all. Every variant is shown side by side, and one that fails has a…" → N6
N6: decision "a variant cannot be built?" → N12 "yes" | N7 "no"
N7: action "Choose Export ▸ Batch, pick 3MF, and build the name with the parameter…" [DLG-PARAM-04] → N8
N8: decision "two variants would get the same file name?" → N13 "yes" | N9 "no"
N9: action "Tick Include baseplate and click Export" → N10
N10: decision "a variant fails?" → N14 "yes" | N11 "no"
N11: end "One file per variant and one for the baseplate are in the chosen folder. The…"
N12: end "its row and its place in the view show the reason; the others are unaffected"
N13: end "Export is disabled and both rows are named"
N14: end "its file is skipped, the rest are written, and the result lists it"
