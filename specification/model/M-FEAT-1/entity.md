---
id: M-FEAT-1
title: Feature
status: active
version: pending
rev: 4
page: ARCH.2
slot: entities
order: 4
level: entity
realizes: [F-HIST-1, F-HIST-2, F-HIST-4, F-FEAT-1, F-PRM-4]
hash: 9b5c644cbd4a
refs: [M-SKT-1]
---

F1: id: string · key — type and number, such as extrude-7; used in persistent names
F2: type: string — a registered feature type
F3: name: string — label in the history, editable
F4: inputs: list<PersistentRef> — faces, edges, regions or bodies it uses; each is a generator path plus a tag, and the fingerprint `seen` of what the part looked like (geometry type, centre, direction, size, neighbour names, the diagonal of the bounding box and how many parts had the name), with which a lost or likely reference is told from a found one
F5: params: map — each setting as a number, choice or expression
F6: suppressed: bool — switched off by the user
F7: condition: object · optional — the ID of a yes/no parameter and the wanted value, yes or no; the feature runs only while the parameter has that value, and a parameter with no value does not meet it
F8: machining: MachiningIntent · optional — operation, tool, depth and side; also the marked-as-machined flag
F9: group: id · optional — in `params` of a `joint`, the ID of the first of the joints that were made together and change together
F10: of: id and role or drawer — in `params` of a `panel` or `slides`, the cabinet or drawers that the step belongs to and which part of them it is
F11: tolerances: map · optional — by the name of a setting, or the ID of a rule of a sketch, how far that size may be off: the type (plusMinus, deviations, limits or fit), the upper and lower deviation as a value in mm or degrees with its formula, and the code of a fit; the geometry never reads it
R1: sketches: → M-SKT-1 (0..*) — profiles it consumes
I1: A suppressed feature, or one whose condition is not met, MUST pass its input through unchanged
I2: An input MUST be stored as a persistent reference, never as an index into a shape
I3: A failed feature MUST keep its settings and inputs so it can be repaired
