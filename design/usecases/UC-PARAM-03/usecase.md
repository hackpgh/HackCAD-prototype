---
id: UC-PARAM-03
title: Copy a set of parameters to another project
status: active
version: 0.17.1
rev: 3
area: PARAM
serves: [F-PRM-2]
realizes: [F-PRM-2.UC-2]
satisfies: [F-PRM-2.AC4]
persona: all
screens: [SCR-PARAM-01, DLG-PARAM-03]
flow: FL-PARAM-03
source: [SRC-15#p39, SRC-18#p6]
maturity: draft
hash: 3b008466eaf5
pins: [definition@0.12.3, design@0.17.2]
refs: [DLG-PARAM-03]
---

G1: Reuse a system's sizes in a second project.
P1: One project holds the parameters, for example in a group named Gridfinity.
T1: The member opens the group's menu in the Parameters panel.
S1: Choose Copy set. The set is on the clipboard.
S2: Open the other project and choose Paste set in its Parameters panel.
S3: Check the list of what will be added, and settle any name that exists already (DLG-PARAM-03).
X1: S2 — the clipboard holds no set → Paste set stays on, and a red line below the list says "This isn't a set of parameters"; nothing is added.
X2: T1 — the member wants the Gridfinity sizes and has no project that holds them → Add the Gridfinity set… in the panel's menu shows the built-in set in the same list (DLG-PARAM-03).
O1: The second project has its own copies. Changing one project does not change the other.
