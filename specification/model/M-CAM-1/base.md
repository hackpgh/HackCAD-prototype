---
id: M-CAM-1
title: Machine profile
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 15
level: entity
realizes: [F-CAM-1, F-CAM-5, F-CAM-6]
hash: 18b2c8ecfd7e
---

F1: id: string · key — for example shapeoko-3-xl
F2: name: string — shown in job setup
F3: travel: Size · optional — X, Y and Z in mm; empty until measured
F4: maxFeed: map — highest feed per axis
F5: spindle: map — lowest and highest speed in rpm
F6: toolChange: enum — midjob, pause or filepertool
F7: bitsetter: bool — the controller re-measures Z after a tool change
F8: probe: bool — can probe the stock surface for height mapping
F9: post: string — dialect template, generic RS-274 by default
F10: source: enum — builtin, space or user
F11: spindleControl: enum — gcode or hand: who starts and stops the spindle
F12: tapping: bool — can run a tapping cycle
F13: axes: map — direction and scale correction per axis, from the air-cut test
F14: zRemeasure: enum — bitsetter, probe or hand: how Z is found again after a bit change
F15: units: enum — output units, mm or in
F16: origin: map — per value: measured, published or not set
I1: A machine whose profile is not Ready (R-CAM-004) MUST NOT be posted to
I2: With bitsetter set, posted files MUST NOT contain a tool length or Z offset
<!-- file: prose.md -->
A CNC machine in the space: how far it travels, how fast, how it changes tools and which G-code it reads (SRC-15#p55-57). Travel can be unknown, as for the Genmitsu today; then the machine can be chosen for planning but not posted to. The Genmitsu changes tools inside a job and re-measures Z with a bitsetter (SRC-31).
