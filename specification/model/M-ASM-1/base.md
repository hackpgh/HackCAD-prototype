---
id: M-ASM-1
title: Component instance
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 9
level: entity
realizes: [F-ASM-1, F-ASM-4, F-LIB-2]
hash: 2b2092985e29
---

F1: id: string · key — for example inst-12
F2: source: SourceRef — part, library snapshot, board, linked file or sub-assembly, by ID
F3: size: string · optional — row of the library size table
F4: mode: enum — reference, part or footprint
F5: transform: Transform — position and rotation in its parent
F6: grounded: bool — fixed in space, the starting point of the assembly
F7: placement: list<PartConstraint> · optional — centre on, concentric, distance, align, equal spacing, symmetric, angle or lock, with value and drive direction
F8: hidden: bool — not drawn
R1: parent: → M-ASM-1 (0..1) — the sub-assembly it belongs to
I1: A sub-assembly MUST NOT contain itself, directly or through others
I2: An instance in reference mode MUST be left out of the BOM and exports
I3: The transform MUST agree with the solved joints and placement rules
<!-- file: prose.md -->
One placed copy of something: a part, a library item, a board, a linked file or a sub-assembly. It stores where it sits and how it was inserted, never the geometry (SRC-15#p45, SRC-15#p47). Flat positioning rules such as "centre on the case window" are kept here too, with the direction they act in: the case drives the part, or the part drives the case (SRC-15#p48).
