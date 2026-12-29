---
id: A-PROF-1
title: Type, printer and machine profiles
status: active
version: pending
rev: 5
page: ARCH.1
slot: elements
order: 9
level: component
realizes: [F-TYPE-1, F-TYPE-2, F-TYPE-3, F-PRT-1, F-CAM-3, F-CAM-6, F-MACH-2]
hash: 656d6daf85ef
refs: [A-FILE-1]
---

P1: provides: type profiles — templates, toolbar groups, tool sets, units, shelves, drawing template and export presets
P2: provides: printer profiles — build volume, slots, nozzle and clearance values
P3: provides: machine profiles and tool library — travel, feeds, spindle, tool change, probe, post the bits the space owns and a starter set from the data of the makers
P4: provides: layered lookup — built-in, then space folder, then user folder, with the source of each value
P5: provides: standard tables shipped as data — ISO 286 fits, thread sizes and material shrink values, each with its source
P6: provides: saw profiles — the kerf and whether parts keep their grain direction on the sheet, built in and changed by a space
U1: uses A-FILE-1 — reads versioned JSON and keeps unknown fields
K1: A profile MUST hold data only; nothing in it is executed
K2: A missing or invalid override file MUST be reported and skipped, and the built-in profile used
K3: A machine profile without measured travel MUST be marked as not ready to post
K4: Built-in profiles MUST be read-only; a change is saved to the space or user folder
