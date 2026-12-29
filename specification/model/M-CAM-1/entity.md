---
id: M-CAM-1
title: Machine profile
status: active
version: pending
rev: 2
page: ARCH.2
slot: entities
order: 15
level: entity
realizes: [F-CAM-1, F-CAM-5, F-CAM-6]
hash: 5249040ea087
refs: [R-CAM-004]
---

F1: id: string · key — for example shapeoko-3-xl
F2: name: string — shown in job setup
F3: travel: Size · optional — X, Y and Z in mm; empty until measured
F4: maxFeed: map — highest feed in X/Y and in Z, in mm/min, for one that is known
F5: spindle: map — lowest and highest speed in rpm
F6: fileMode: enum — setup or bit: one file for each setup with a pause for each bit, or one file for each bit
F7: bitsetter: bool — the controller re-measures Z after a tool change
F8: probe: bool — can probe the stock surface for height mapping
F9: template: map — the dialect: its name, the extension of its files, and the blocks start, end, spindle start, spindle stop, bit change and probe with their placeholders
F10: owner: enum — builtin, space or member; worked out from where the file lies, never read from it
F11: spindle.control: enum — gcode or hand: who starts and stops the spindle
F12: tapping: bool — can run a tapping cycle
F13: axes: map — direction and scale correction per axis, from the air-cut test
F14: zRemeasure: enum — bitsetter, probe or hand: how Z is found again after a bit change
F15: units: enum — output units, mm or in
F16: origins: map — per value: measured, published or not set, with the source, its link and the date it was checked
F17: airCut: enum · optional — outstanding or confirmed; empty for a machine that needs none
I1: A machine whose profile is not Ready (R-CAM-004) MUST NOT be posted to
I2: With bitsetter set, posted files MUST NOT contain a tool length or Z offset
