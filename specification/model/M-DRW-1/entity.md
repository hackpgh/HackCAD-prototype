---
id: M-DRW-1
title: Drawing sheet
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 12
level: entity
realizes: [F-DRW-1, F-DRW-2, F-DRW-3, F-DRW-4]
hash: b86e25f3a5af
---

F1: id: string · key — for example sheet-1
F2: size: enum — A4, A3, Letter or Tabloid
F3: projection: enum — first or third angle
F4: template: string — title block and border, from the type profile
F5: views: list<View> — source, direction or section line, scale, position and hidden-line setting
F6: annotations: list<Annotation> — dimensions, hole table, datum labels, tolerance symbols and notes, each tied to model references
R1: parts: → M-PART-1 (0..*) — what the views show
R2: instances: → M-ASM-1 (0..*) — assemblies the views show
I1: A dimension MUST measure the model, and its value MUST NOT be typed over
I2: An annotation whose reference is lost MUST stay on the sheet, marked
