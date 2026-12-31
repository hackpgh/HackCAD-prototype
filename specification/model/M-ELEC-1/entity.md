---
id: M-ELEC-1
title: Electronic part and net
status: active
version: pending
rev: 2
page: ARCH.2
slot: entities
order: 18
level: entity
realizes: [F-ELEC-3, F-ELEC-6, F-ELEC-7]
hash: df462975b461
refs: [M-LIB-1]
---

F1: id: string · key — reference designator, such as R1 or U1
F2: value: string · optional — for example 220 Ω
F3: pins: list<Pin> — number, name and role of each pin
F4: ratings: map · optional — voltage, current and polarity limits
F5: nets: list<Net> — id, name, role (supply, ground or signal) and the pins on it, as designator.number; a merged net keeps the older id
F6: body: string · optional — the bought part of the model that this part of the circuit is; set for a part that stands beside the boards
F7: wires: list<Wire> · optional — the loose wires a member drew or gave a length: from, to and the typed length; every other row of the wiring list is worked out
F8: schematic: Placement · optional — where its symbol sits in the schematic view
F9: prefix: string — of the library part, such as R or LDR
F10: library: string — the ID of the library part
F11: names: map · optional — the names in code that a member gave to pins of a controller, by designator.number
R1: part: → M-LIB-1 (1) — the library part with its footprint and pins
I1: A pin MUST be on at most one net
I2: Reference designators MUST be unique in the project
I3: Changing a connection in any view MUST change it here
