---
id: A-PROF-1
title: Type, printer and machine profiles
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 9
level: component
realizes: [F-TYPE-1, F-TYPE-2, F-TYPE-3, F-PRT-1, F-CAM-3, F-CAM-6, F-MACH-2]
hash: 2e6acf031859
---

P1: provides: type profiles — templates, toolbar groups, tool sets, units, shelves, drawing template and export presets
P2: provides: printer profiles — build volume, slots, nozzle and clearance values
P3: provides: machine profiles and tool library — travel, feeds, spindle, tool change, probe, post and the bits the space owns
P4: provides: layered lookup — built-in, then space folder, then user folder, with the source of each value
P5: provides: standard tables shipped as data — ISO 286 fits, thread sizes and material shrink values, each with its source
U1: uses A-FILE-1 — reads versioned JSON and keeps unknown fields
K1: A profile MUST hold data only; nothing in it is executed
K2: A missing or invalid override file MUST be reported and skipped, and the built-in profile used
K3: A machine profile without measured travel MUST be marked as not ready to post
K4: Built-in profiles MUST be read-only; a change is saved to the space or user folder
<!-- file: prose.md -->
Loads everything a space can configure as data. A type profile sets the start templates, toolbar layout, units, library shelves, drawing template and export presets of a project type; there are four: Woodworking, 3D print, Electronics and Machining (SRC-15#p4-6, SRC-15#p45). A printer profile holds build volume, colour slots and clearance values. A machine profile holds travel, maximum feed and spindle speed, the tool-change method, probe and bitsetter support, and the G-code post (SRC-15#p55). The tool library lists the bits the space owns.

Profiles ship with the app. A space can override them from a shared folder, and a user from their own folder; the nearest one wins field by field. Version 1 ships the Prusa MK4, the Bambu P1S with AMS, the Shapeoko 3 XL, and the Genmitsu as a machine that cannot post until its travel has been entered. The Genmitsu profile changes tools inside a job, because the space's own controller re-measures Z with a bitsetter (SRC-31).

Adding a project type or a machine is therefore a data file, not code.
