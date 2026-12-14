---
id: A-CAM-3
title: G-code post
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 19
level: component
realizes: [F-CAM-5, F-CAM-6, F-CAM-8]
hash: e7d4d622e30f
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
<!-- file: prose.md -->
Writes the G-code. Toolpaths become generic RS-274, which all the space's machines accept, through a template per controller dialect (SRC-15#p34, SRC-15#p55). G-code can break a machine or hurt someone, so this component is built to refuse: it posts nothing while the simulation is missing, out of date or shows an error, and nothing for a machine whose travel is unknown (SRC-15#p56).

Each file starts with a commented summary of tools, setups, stock and zero. A dry run raises Z so the machine cuts air; it is on by default for a member's first job on a machine.

Tool changes follow the machine profile. A machine that changes tools inside a job gets one file per setup (per side, for a board) with the changes inside it; a machine that cannot gets one file per tool. The Genmitsu changes tools mid-job: its controller re-measures Z with a bitsetter after each change, so the post writes the change and never a Z offset of its own (SRC-31). The exact command that controller expects is still open and is a setting in its dialect template.
