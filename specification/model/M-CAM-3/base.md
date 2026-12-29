---
id: M-CAM-3
title: Cutting tool
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 17
level: entity
realizes: [F-CAM-3]
hash: b5038a601501
---

F1: id: string · key — for example flat-1-4-2f
F2: shopName: string — the label on the drawer
F3: type: enum — flat, ball, bullnose, vbit, taperedball, drill, countersink, surfacing or compression
F4: diameter: decimal — in mm, also kept as typed in inches
F5: geometry: map — cutting length, total length, flutes, tip angle, tip width or corner radius, as the type needs
F6: direction: enum · optional — upcut, downcut or compression
F7: presets: list<Preset> — chip load, feed, plunge, speed and depth per material
F8: owned: bool — the space has this bit
F9: number: int · optional — tool number used in G-code
I1: Diameter and cutting length MUST be greater than zero
I2: Tool numbers MUST be unique within one job
<!-- file: prose.md -->
A cutter in the tool library. It has the name members use for it, its shape, and tested feeds per material, so the app can recommend it and simulate it (SRC-15#p55-56). Bits the space owns are preferred.
