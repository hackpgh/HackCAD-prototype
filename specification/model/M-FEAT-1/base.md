---
id: M-FEAT-1
title: Feature
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 4
level: entity
realizes: [F-HIST-1, F-HIST-2, F-HIST-4, F-FEAT-1, F-PRM-4]
hash: 34023e995cf8
---

F1: id: string · key — type and number, such as extrude-7; used in persistent names
F2: type: string — a registered feature type
F3: name: string — label in the history, editable
F4: inputs: list<PersistentRef> — faces, edges, regions or bodies it uses; each is a generator path plus a tag
F5: params: map — each setting as a number, choice or expression
F6: suppressed: bool — switched off by the user
F7: condition: string · optional — name of a yes/no parameter; the feature runs only when it is yes
F8: machining: MachiningIntent · optional — operation, tool, depth and side; also the marked-as-machined flag
R1: sketches: → M-SKT-1 (0..*) — profiles it consumes
I1: A suppressed feature, or one whose condition is no, MUST pass its input through unchanged
I2: An input MUST be stored as a persistent reference, never as an index into a shape
I3: A failed feature MUST keep its settings and inputs so it can be repaired
<!-- file: prose.md -->
One step in the history: a sketch, an extrude, a fillet, a joint cut. It stores its type, what it refers to and its settings. The ordered list of features is the timeline the user sees (SRC-15#p46). Modules add their own types, so the settings are checked against the schema of the type.
