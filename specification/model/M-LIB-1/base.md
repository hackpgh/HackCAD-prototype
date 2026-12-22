---
id: M-LIB-1
title: Library component
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 8
level: entity
realizes: [F-LIB-1, F-LIB-2, F-LIB-3]
hash: 6365743b5a66
---

F1: id: string · key — stable across library versions
F2: version: string — changes when dimensions change
F3: category: string — shelf, such as Fasteners or Boards
F4: origin: enum — builtin, space or user
F5: exposed: list<string> — parameters a user may set; the rest are locked
F6: sizes: list<Row> · optional — named sizes such as M3 × 8
F7: connectors: list<Connector> — named frames: shaft axis, mounting holes, bottom face, ports
F8: footprint: list<Feature> · optional — holes, pockets and bosses made in the host
F9: metadata: map — dimension source, tags, BOM name, supplier part, owner and licence
F10: electrical: map · optional — pins with their roles, and ratings
R1: part: → M-PART-1 (1) — the parametric part itself
I1: A template MUST hold data only
I2: Metadata MUST name where the dimensions come from
<!-- file: prose.md -->
A reusable part with adjustable settings: a screw, a stepper motor, an ESP32 board, a drawer slide, or a template published by a member. It is a HackCAD part with exposed parameters, a size table, connectors for snapping and a footprint for what it cuts into its host (SRC-15#p47, SRC-15#p50-51).
