---
id: A-CAM-3
title: G-code post
status: active
version: 0.3.0
rev: 1
page: ARCH.1
slot: elements
order: 19
level: component
realizes: [F-CAM-5, F-CAM-6, F-CAM-8]
hash: ace2f194277a
refs: [A-CAM-1, A-CAM-2, A-DRW-1, A-PROF-1]
---

P1: provides: `post(job, options)` — one or more G-code files with names, or the reasons posting is blocked
P2: provides: setup sheet — tools, stock, zero, flip direction and run time, as a printable page
P3: provides: air-cut test file for the machine setup wizard — a square, a circle and a Z move
P4: provides: dialect templates — header, units, arcs, tool change and end, as data files
U1: uses A-CAM-1 — moves, tools and setups
U2: uses A-CAM-2 — the simulation result that allows posting
U3: uses A-PROF-1 — travel, tool-change method and dialect of the machine
U4: uses A-DRW-1 — layout of the setup sheet
K1: A file MUST NOT be written while the simulation is missing, out of date or has an error
K2: Every move MUST lie inside the machine's travel, and a machine without measured travel MUST NOT be posted to
K3: Every file MUST begin with comments naming the tools, setup, stock and zero, and MUST set units and positioning mode before the first move
K4: Around a tool change the post MUST retract to safe height and stop the spindle, and MUST NOT write a tool length or Z offset for a machine that re-measures Z
K5: A dialect template MUST be data; it cannot switch off the checks in K1 and K2
