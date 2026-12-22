---
id: R-APP-024
title: Speed on the hardware floor
status: active
version: pending
rev: 1
page: REQ.APP
slot: reqs
order: 24
source: [F-APP-5.AC3, F-APP-5.C3, F-VIEW-1.AC4, SRC-15#p57]
constrained_by: [A-UI-1, A-REND-1]
requires: [R-VIEW-001]
hash: 8fe09525e5e2
pins: [specification@0.20.9]
refs: [A-REND-1, A-UI-1]
---

C1: A-UI-1 MUST show an empty project within 3 s of being started from a warm disk on the hardware floor.
C2: A-REND-1 MUST draw a model of 500,000 triangles at 60 frames per second, 1920 × 1080, while orbiting on the hardware floor.
C3: A-REND-1 MUST use coarser meshes for parts small on the screen while the camera moves, when a model exceeds 500,000 triangles, and keep at least 30 frames per second at 2,000,000.
C4: A-REND-1 MUST return to full detail within 500 ms of the camera stopping.
C5: A-UI-1 MUST stay below 1.5 GB of memory with the flying toaster project (S8) open.
V1: The measurements are recorded for each release; a step of more than 10 % for the worse fails the build.
