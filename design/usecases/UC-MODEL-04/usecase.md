---
id: UC-MODEL-04
title: Edit a sketch that already made a solid
status: active
version: 0.13.4
rev: 2
area: MODEL
maturity: draft
persona: all
serves: [F-HIST-4, F-HIST-5]
realizes: [F-HIST-4.UC-1, F-HIST-5.UC-1]
satisfies: [F-HIST-4.AC1, F-HIST-4.AC2, F-HIST-4.AC3, F-HIST-5.AC1, F-HIST-5.AC2, F-HIST-5.AC3, F-HIST-5.AC4, F-HIST-5.AC5]
screens: [SCR-MODEL-02, SCR-MODEL-04]
flow: FL-MODEL-03
source: [SRC-16#p29, SRC-28#p5, SRC-28#p7, SRC-28#p8]
hash: d7a4871f5df6
pins: [definition@0.10.2, design@0.15.11]
refs: [SCR-MODEL-02, SCR-MODEL-04]
---

G1: Change an old sketch while seeing the finished part.
P1: A sketch feeds at least one later step.
T1: The member double-clicks the sketch in the History bar (SCR-MODEL-02).
S1: The sketch opens with the amber banner and the Used by strip (SCR-MODEL-04), and the finished part stays visible.
S2: The member drags a point; the sketch follows at once, and the solid catches up shortly after the drag pauses.
S3: The member compares the new solid with the dashed old outline.
S4: The member clicks Finish sketch, then Back to latest if the banner is still shown.
X1: S1 — the member wants the part as it was → "At this step" in the banner shows it.
X2: S2 — a later step can no longer be built → its chip turns red with the reason; the sketch edit is kept.
X3: S2 — the part is slow to rebuild → the sketch still follows the pointer; the solid is rebuilt in the background and only the newest result is shown; when one rebuild takes longer than 1 s it is rebuilt when the pointer is let go and the hint bar says so (not built yet).
X4: S3 — another step needs changing → clicking its chip in the Used by strip finishes the sketch and opens that step's panel; the sketch opens again when the panel closes, as one tool works at a time.
O1: The sketch and the part are changed; the old outline disappears when the sketch is finished.
