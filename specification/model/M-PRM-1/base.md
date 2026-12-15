---
id: M-PRM-1
title: Parameter
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 6
level: entity
realizes: [F-PRM-1, F-PRM-2]
hash: 852f4e91b7c9
---

F1: name: string · key — letters, digits and _, starting with a letter; unique in its scope
F2: expression: string — for example travel + 100 or 3 in + 5 mm
F3: kind: enum — length, angle, count or yesno
F4: scope: enum — project or part; printer, material and template values are looked up, not stored here
F5: note: string · optional — what the value is for
I1: Names MUST be unique within one scope; a part value hides a project value of the same name
I2: The expressions of a document MUST NOT form a cycle
I3: A parameter that is in use MUST NOT be deleted without a replacement
<!-- file: prose.md -->
A named value such as `wall = 2 mm` that can be used in any number field. Its formula is kept exactly as typed; the result is computed. The scope says where the name is known and who may change it (SRC-15#p39).
