---
id: R-CAM-032
title: Depth map from a model or mesh
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 32
source: [F-CAM-7.AC2, F-CAM-7.C2]
constrained_by: [A-CAM-1, A-KERN-1, A-XCH-1]
design: [DLG-CAM-05.E1]
requires: [R-CAM-031]
hash: 735779c40e05
pins: [specification@0.20.9]
---

C1: A-CAM-1 MUST make a depth map from a body or an imported mesh by measuring its highest surface along a chosen direction on a grid of 0.1 mm by default.
C2: A-CAM-1 MUST scale the depth to the chosen maximum while the proportions in width and height are kept.
C3: A-CAM-1 MUST offer true scale.
C4: A-CAM-1 MUST work with a mesh that has holes or flipped faces.
C5: A-CAM-1 MUST treat places without a surface as the base.
C6: A-CAM-1 MUST report surfaces hidden under an overhang as "not carved", with their share of the area.
C7: A-CAM-1 MUST be able to save the depth map as a 16-bit PNG.
V1: A half sphere gives a map whose heights match the sphere.
