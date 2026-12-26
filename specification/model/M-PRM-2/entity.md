---
id: M-PRM-2
title: Parameter set and variant
status: active
version: 0.21.1
rev: 1
page: ARCH.2
slot: entities
order: 7
level: entity
realizes: [F-PRM-2, F-PRM-3]
hash: bd1ed6ace6c6
refs: [M-PRM-1]
---

F4: columns: list<ParameterID> — the parameters the table varies; a project has at most one table
F5: rows: list<Row> — each with an id, a name, a quantity of 0 or more and one formula per varied parameter
R1: parameters: → M-PRM-1 (0..*) — the parameters it sets
I1: Every row MUST have a value for every column
I2: Row names MUST be unique in a table
