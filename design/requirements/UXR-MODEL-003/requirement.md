---
id: UXR-MODEL-003
title: One meaning per colour in history
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-HIST-3, F-HIST-4]
satisfies: [F-HIST-3.AC2]
source: [SRC-16#p8, SRC-16#p9, SRC-18#p2]
hash: 3d9e50d7cbd5
pins: [definition@0.5.1, design@0.10.8]
---

C1: Orange fill MUST mean "changed by this step" and nothing else in history pictures and Split view.
C2: Amber MUST mark the step being edited and warnings; red MUST mark failure; grey MUST mark steps that are not built or suppressed.
C3: Pictures of one part MUST share direction and scale.
V1: A part with one step in each state shows each colour with only its own meaning, in the light and the dark theme.
