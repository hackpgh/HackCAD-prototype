---
id: M-ASM-1
title: Component instance
status: active
version: pending
rev: 2
page: ARCH.2
slot: entities
order: 9
level: entity
realizes: [F-ASM-1, F-ASM-4, F-LIB-2]
hash: dfd15039507d
---

F1: id: string · key — for example inst-12
F2: source: SourceRef — a part of the project, also one that came from the library, or a sub-assembly, by ID; a board or a linked file is kept and shown as missing until these can be placed
F3: size: string · optional — not used so far: an instance has the size of its part, and another size is another part
F4: mode: enum — part, reference or footprint; footprint is kept but not offered for a placed part yet
F5: transform: Transform — position and rotation in its parent, as twelve numbers: the three rows of the turn, then the shift in mm
F6: grounded: bool — the part of its sub-assembly that joints leave where it is; without one it is the first
F7: placement: list<PartConstraint> · optional — centre on, concentric, distance, align, equal spacing, symmetric, angle or lock, with value and drive direction
F8: hidden: bool — not drawn, but still exported
F9: name: string — for example "Y rail"
F10: loose: bool — a member deleted its automatic joint, so it gets none again
R1: parent: → M-ASM-1 (0..1) — the sub-assembly it belongs to, by the ID of the sub-assembly and not of one of its placings; none for the assembly of the project
I1: A sub-assembly MUST NOT contain itself, directly or through others
I2: An instance in reference mode MUST be left out of the BOM and exports
I3: The transform MUST agree with the solved joints and placement rules
