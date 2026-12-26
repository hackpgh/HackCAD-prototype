---
id: M-PRM-2
title: Parameter set and variant
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 7
level: entity
realizes: [F-PRM-2, F-PRM-3]
hash: 7b2bc2881ee5
---

F1: id: string · key — for example variants-1
F2: kind: enum — set or variants
F3: name: string — for example Bin sizes
F4: columns: list<string> — parameter names the table controls
F5: rows: list<Row> — a name and one expression per column
F6: activeRow: string · optional — the variant shown in the model
F7: namePattern: string · optional — export file name with parameter names in braces
R1: parameters: → M-PRM-1 (1..*) — the parameters it sets
I1: Every row MUST have a value for every column
I2: Row names MUST be unique in a table
<!-- file: prose.md -->
A group of parameter values handled together. As a set it can be copied between projects, such as a Gridfinity set with `grid = 42`. As a variant table it lists several versions of one design, one row each, for switching and batch export (SRC-15#p17, SRC-15#p29).
