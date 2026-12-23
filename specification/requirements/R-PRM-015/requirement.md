---
id: R-PRM-015
title: See a variant, or all of them
status: active
version: pending
rev: 1
page: REQ.PRM
slot: reqs
order: 15
source: [F-PRM-3.C2, F-PRM-3.C3, F-PRM-3.AC1, F-PRM-3.AC2]
constrained_by: [A-DOC-1, A-EVAL-1, A-REND-1, A-UI-1]
requires: [R-PRM-014]
design: [SCR-PARAM-03.E4, SCR-PARAM-03.E5, SCR-PARAM-03.S3, SCR-PARAM-03.S4, SCR-PARAM-03.I2]
hash: d70fdd795152
pins: [specification@0.20.9]
refs: [A-DOC-1, A-EVAL-1, A-REND-1, A-UI-1]
---

C1: A-DOC-1 MUST set the varied parameters to a variant's values when its row is clicked, as one undo step.
C2: A-REND-1 MUST bring the model to the new sizes at once, without animating them.
C3: A-UI-1 MUST highlight the row whose values the model has at present, and none when no row matches.
C4: A-REND-1 MUST draw for each row a thumbnail of the variant in the fixed three-quarter view of the history pictures, at 160 × 110 px.
C5: A-EVAL-1 MUST build the variants for thumbnails and for Show all in the background, so that editing is never blocked, and reuse a variant's result while its values and the features are unchanged.
C6: A-REND-1 MUST show on Show all every variant side by side with its name, at least 10% of the widest one apart.
C7: A-UI-1 MUST mark each row with a green tick when the variant builds without errors, and otherwise with a red warning and the first reason.
C8: A-UI-1 MUST keep the other variants on show when one fails, and show the failed one's last good steps in red.
V1: The four bins are clicked and shown together, one of them made to fail, and the states are read.
