---
id: UC-PARAM-04
title: Build and export a family of sizes
status: active
version: 0.16.7
rev: 1
area: PARAM
serves: [F-PRM-3]
realizes: [F-PRM-3.UC-1, F-PRM-3.UC-2]
satisfies: [F-PRM-3.AC1, F-PRM-3.AC2, F-PRM-3.AC3, F-PRM-3.AC4]
persona: all
screens: [SCR-PARAM-03, DLG-PARAM-04]
flow: FL-PARAM-04
source: [SRC-18#p31, SRC-25#p13, SRC-25#p14, SRC-25#p15]
maturity: draft
hash: 692d6ee53a19
pins: [definition@0.11.1, design@0.16.6]
refs: [DLG-PARAM-04, SCR-PARAM-03]
---

G1: Define the sizes needed, check them and export them all.
P1: The part's main sizes are parameters.
T1: The member clicks Parameters ▸ Variants.
S1: Tick the parameters that vary; each becomes a column (SCR-PARAM-03).
S2: Add a row per variant: a name, its values and a quantity. A thumbnail appears in each row.
S3: Click a row. The model animates to those sizes.
S4: Click Show all. Every variant is shown side by side, and one that fails has a red warning.
S5: Choose Export ▸ Batch, pick 3MF, and build the name with the parameter buttons (DLG-PARAM-04).
S6: Tick Include baseplate and click Export.
X1: S4 — a variant cannot be built → its row and its place in the view show the reason; the others are unaffected.
X2: S5 — two variants would get the same file name → Export is disabled and both rows are named.
X3: S6 — a variant fails → its file is skipped, the rest are written, and the result lists it.
O1: One file per variant and one for the baseplate are in the chosen folder. The model is at the sizes it had.
