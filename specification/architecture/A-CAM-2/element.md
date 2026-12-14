---
id: A-CAM-2
title: Stock simulation
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 18
level: component
realizes: [F-CAM-4, F-CAM-5, F-CAM-7]
hash: 9932fd32fb32
---

P1: provides: `simulate(job)` — warnings and errors per operation, remaining stock and run time
P2: provides: playback data — the stock height field and tool position at any moment, for the viewport
P3: provides: run-time estimate per operation and per setup
P4: provides: workholding check — clamp contact on the as-cast shape, with thin and rough faces
U1: uses A-CAM-1 — toolpaths, stock and setups
U2: uses A-PROF-1 — travel, feeds and tool geometry
K1: Gouges, rapid moves through stock and moves outside travel MUST be errors; uncut material MUST be a warning
K2: Warnings MUST be computed without a graphics card and MUST be the same on every platform
K3: A simulation result MUST be marked out of date as soon as the job, tool, machine or model it used changes
