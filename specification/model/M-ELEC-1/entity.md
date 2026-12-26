---
id: M-ELEC-1
title: Electronic part and net
status: active
version: 0.21.1
rev: 1
page: ARCH.2
slot: entities
order: 18
level: entity
realizes: [F-ELEC-3, F-ELEC-6, F-ELEC-7]
hash: b8981e31d4b8
refs: [M-LIB-1]
---

F1: id: string · key — reference designator, such as R1 or U1
F2: value: string · optional — for example 220 Ω
F3: pins: list<Pin> — number, name and role of each pin
F4: ratings: map · optional — voltage, current and polarity limits
F5: nets: list<Net> — id, name, role (supply, ground or signal) and the pins on it, as designator.number; a merged net keeps the older id
F6: offBoard: bool — wired to the board instead of mounted on it
F7: wires: list<Wire> · optional — for off-board parts: from, to, length and gauge
F8: schematic: Placement · optional — where its symbol sits in the schematic view
F9: prefix: string — of the library part, such as R or LDR
F10: library: string — the ID of the library part
R1: part: → M-LIB-1 (1) — the library part with its footprint and pins
I1: A pin MUST be on at most one net
I2: Reference designators MUST be unique in the project
I3: Changing a connection in any view MUST change it here
