---
id: R-ASM-008
title: Exploded view and build order
status: active
version: pending
rev: 2
page: REQ.ASM
slot: reqs
order: 8
source: [F-ASM-3.C1]
constrained_by: [A-ASM-1, A-REND-1]
design: [SCR-ASM-02.E1, SCR-ASM-02.E2, SCR-ASM-02.I2]
requires: [R-ASM-004]
hash: 410b7435ca40
pins: [specification@0.21.4]
refs: [A-ASM-1, A-UI-1]
---

C1: A-ASM-1 MUST move each part along its joint's axis or face direction, in the reverse order of joining, so that at 100% no two parts' boxes overlap.
C2: A-ASM-1 MUST list the build order as numbered steps that follow the slider.
C3: A-ASM-1 MUST let the member reorder them.
C4: A-ASM-1 MUST NOT change any position, joint or study.
C5: A-ASM-1 MUST return every part exactly to its place at 0%.
C6: A-UI-1 MUST let Space play the explosion, or reverse it, while the Explode panel is open, and only then.
C7: A-ASM-1 MUST keep a sub-assembly together as one step unless it is opened.
V1: The handheld can be read from the exploded view as a sequence of steps.
