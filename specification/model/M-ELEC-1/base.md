---
id: M-ELEC-1
title: Electronic part and net
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 18
level: entity
realizes: [F-ELEC-3, F-ELEC-6, F-ELEC-7]
hash: 9c8fb0e9f911
---

F1: id: string · key — reference designator, such as R1 or U1
F2: value: string · optional — for example 220 Ω
F3: pins: list<Pin> — number, name, role and net name of each pin
F4: ratings: map · optional — voltage, current and polarity limits
F5: rails: list<Net> — named nets such as 5V and GND, with a colour
F6: offBoard: bool — wired to the board instead of mounted on it
F7: wires: list<Wire> · optional — for off-board parts: from, to, length and gauge
F8: schematic: Placement · optional — where its symbol sits in the schematic view
R1: part: → M-LIB-1 (1) — the library part with its footprint and pins
I1: A pin MUST be on at most one net
I2: Reference designators MUST be unique in the project
I3: Changing a connection in any view MUST change it here
<!-- file: prose.md -->
An electronic part and the nets its pins are on. All the nets together are the project's one netlist, shared by every board, breadboard and schematic (SRC-15#p47). Parts are placed on layouts, but connections exist only here.
