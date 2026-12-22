---
id: R-APP-912
title: Smooth view with large models
status: active
version: pending
rev: 1
page: REQ.APP
slot: reqs
order: 912
source: [A-REND-1.K2, F-APP-5, SRC-15#p57]
constrained_by: [A-REND-1]
requires: [R-APP-909]
hash: c92ac7311c74
pins: [specification@0.20.9]
refs: [A-REND-1]
---

C1: A-REND-1 MUST draw a 500,000-triangle scene at 1920 × 1080 on the hardware floor with 95% of frames in 16.7 ms or less during a 10 s orbit
C2: A-REND-1 MUST draw at most 500,000 triangles per frame while the camera moves, using lighter meshes for parts that are small on screen
C3: A-REND-1 MUST draw the full-detail meshes again within 500 ms after the camera stops
C4: A-REND-1 MUST use a lighter mesh only where its outline is within 1 pixel of the full mesh on screen, unless C2 cannot be held otherwise
V1: The orbit of a 2,000,000-triangle scene never draws more than 500,000 triangles in a frame, and its still picture matches the full-detail one
