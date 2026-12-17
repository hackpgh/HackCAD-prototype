---
id: R-CAM-018
title: Flip animation and flip wording
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 18
source: [F-CAM-1.AC4, F-CAM-1.C5]
constrained_by: [A-UI-1, A-REND-1, A-CAM-1]
design: [DLG-CAM-02.E2, DLG-CAM-02.E4, DLG-CAM-02.E5, DLG-CAM-02.A1, SCR-CAM-04.E4]
requires: [R-CAM-017]
hash: 18d29700b4b6
pins: [specification@0.10.28]
---

C1: A-REND-1 MUST show the blank turning about the chosen axis in 1 to 2 s with its front edge marked.
C2: A-REND-1 MUST repeat the animation on request.
C3: A-UI-1 MUST show three still pictures instead when the system asks for reduced motion.
C4: A-CAM-1 MUST produce the flip's sentence from the axis: X, "Turn the blank over so that the front edge goes to the back."; Y, "Turn the blank over so that the left edge goes to the right.".
C5: A-UI-1 MUST show the same sentence in the panel and on the setup sheet, and the result of the pin check beside it.
V1: The words, the animation and the second setup's coordinates describe the same turn.
