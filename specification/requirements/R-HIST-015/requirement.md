---
id: R-HIST-015
title: List the steps that made a face
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 15
requires: [R-HIST-004, R-HIST-013]
source: [F-HIST-4.AC4]
constrained_by: [A-NAME-1, A-UI-1]
design: [SCR-MODEL-02.I4, SCR-MODEL-04.I1]
hash: 99257e8a55ad
pins: [specification@0.10.28]
---

C1: A-NAME-1 MUST list for any face the steps that made or changed it, newest first, followed by the sketch it came from.
C2: A-NAME-1 MUST include a pattern or mirror step for a face of a copy, with the original's steps after it.
C3: A-UI-1 MUST show this list on right-click ▸ Edit on a face, each entry with name and key value, such as "Fillet 2 — r_top".
C4: A-UI-1 MUST open the chosen step with the editing banner, and highlight the faces of the hovered entry.
V1: The list of a rounded corner is fillet, extrude, sketch.
