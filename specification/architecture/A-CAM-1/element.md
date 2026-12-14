---
id: A-CAM-1
title: Toolpath engine
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 17
level: component
realizes: [F-CAM-1, F-CAM-2, F-CAM-3, F-CAM-7, F-CAM-8]
hash: b5b63d7004ce
---

P1: provides: `toolpath(job, setup, operation)` — moves with feed and spindle speed, as a cancellable job
P2: provides: operations from model features, and the explanation of each
P3: provides: tool recommendation with its reason, and feeds and speeds in Gentle, Normal and Fast
P4: provides: two-sided setups — flip axis, registration pins and pin alignment check
P5: provides: height fields — from images, models and meshes
P6: provides: board milling job — isolation per side, one drill operation per hole size, and outline with tabs last
U1: uses A-DOC-1 — job, setup and operation commands
U2: uses A-EVAL-1 — the finished and as-cast shapes and their machining intent
U3: uses A-KERN-1 — face outlines, sections and surface meshes
U4: uses A-PROF-1 — machine limits, tool library and presets
U5: uses A-ELEC-1 — copper, drill and outline layers, and the design check result
U6: uses A-XCH-1 — copper layers imported from SVG or DXF
K1: 2.5D operations MUST be recomputed in under 2 s after a model edit
K2: A 300 × 300 mm relief at 0.1 mm resolution SHOULD finish in under 60 s, in the background, and MUST be cancellable
K3: A toolpath MUST NOT cut into the finished part by more than 0.01 mm
K4: A space where the tool does not fit MUST be reported, not skipped silently
K5: A board with an unresolved design check error MUST NOT get a job that can be posted
