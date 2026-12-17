---
id: R-CAM-012
title: Toolpaths keep up with the model
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 12
source: [F-CAM-2.AC5, F-CAM-2.C5, F-CAM-4.AC5]
constrained_by: [A-CAM-1, A-EVAL-1]
design: [SCR-CAM-01.E4, SCR-CAM-01.S3, SCR-CAM-01.S4, SCR-CAM-03.S5]
requires: [R-CAM-010]
hash: 871a40f3e1c6
pins: [specification@0.10.15]
---

C1: A-CAM-1 MUST make the affected 2.5D toolpaths again within 2 s of an edit, for the router table job on the minimum hardware.
C2: A-CAM-1 MUST make again only operations whose inputs changed.
C3: A-CAM-1 MUST cancel a calculation when a newer edit arrives.
C4: A-CAM-1 MUST NOT publish a result from a cancelled calculation.
C5: A-CAM-1 MUST mark the job's simulation and its posted files out of date at the moment that the edit is committed.
C6: A-CAM-1 MUST mark an operation whose path could not be made as a problem.
C7: A-CAM-1 MUST NOT keep showing or posting its earlier path.
V1: No sequence of edits leaves an old path that looks current.
