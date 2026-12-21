---
id: UC-CAM-01
title: Set up and simulate a two-sided job
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
persona: [all]
serves: [F-CAM-1, F-CAM-2, F-CAM-3, F-CAM-4]
realizes: [F-CAM-1.UC-1, F-CAM-1.UC-2, F-CAM-1.UC-3, F-CAM-2.UC-1, F-CAM-2.UC-3, F-CAM-3.UC-1, F-CAM-3.UC-2, F-CAM-4.UC-1, F-CAM-4.UC-2]
satisfies: [F-CAM-1.AC1, F-CAM-1.AC2, F-CAM-1.AC4, F-CAM-1.AC6, F-CAM-2.AC1, F-CAM-2.AC2, F-CAM-2.AC5, F-CAM-3.AC1, F-CAM-3.AC2, F-CAM-3.AC3, F-CAM-4.AC1]
screens: [SCR-CAM-01, DLG-CAM-01, SCR-CAM-02, SCR-CAM-06, DLG-CAM-02, SCR-CAM-03]
source: [SRC-15#p9, SRC-16#p24, SRC-16#p25, SRC-20#p18]
hash: 82278bc6212a
pins: [definition@0.3.0, design@0.4.8]
---

G1: Turn a model with pockets, text and holes into a simulated two-sided job (SRC-15's UC-16).
P1: The model has machining features, and a ready machine profile exists.
T1: The member clicks the CAM tab, or selects a face in Model and switches to CAM.
S1: The empty CAM workspace (SCR-CAM-01) offers Job setup; the member clicks it.
S2: In Job setup (DLG-CAM-01) the member picks the machine, the stock and the zero, sees that the blank fits, and clicks Create job.
S3: Setup A appears with one operation per machining feature; the member opens each one (SCR-CAM-02), reads the recommended bit and its reason, and clicks Use this tool.
S4: The member clicks Add setup and chooses On X axis (DLG-CAM-02), watches the flip and sees that the pin holes line up.
S5: The member clicks Simulate and watches the cut (SCR-CAM-03).
S6: The panel reads 0 warnings for both setups, and Post G-code becomes available.
X1: S2 — the blank is larger than the machine's travel → the size line turns red with both sizes, and Create job is unavailable.
X2: S3 — the space has no suitable bit → an amber card offers the substitute with its consequence, or Add bit.
X3: S4 — a pin hole does not return to its place → the check names the pin and the distance, and offers Put pins on the axis.
X4: S5 — the simulation has findings → each is listed; clicking one jumps to the move and selects the operation.
X5: S6 — the model is edited afterwards → toolpaths refresh, the result is marked out of date, and Simulate is offered again.
X6: S4 — the member uses other CAM software → Export side saves DXF or SVG for the chosen setup.
O1: A job with two setups, a current clean simulation and a run time for each is stored in the project.
<!-- file: prose.md -->
Follows the router table tutorial, steps 16 to 21. Nothing is posted in this use case; see UC-CAM-05.
