---
id: A-FILE-1
title: Project file format
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 8
level: component
realizes: [F-APP-1, F-APP-2]
hash: d5b575657ce7
---

P1: provides: `read(path)` and `write(path, document)` — a whole project, with problems listed by field
P2: provides: `migrate(json)` — the chain of version steps up to the current format
P3: provides: journal — append a command, list the commands since a save, and clear
P4: provides: shape cache — store and fetch a shape by its input hash
P5: provides: JSON reader and writer with stable key order and unknown fields kept
K1: Saving MUST write a temporary file and then replace the target, so a crash never leaves a half-written project
K2: Saving an unchanged document twice MUST give byte-identical JSON
K3: Unknown fields MUST be preserved on save at every level of the document
K4: A file with a newer major format version MUST NOT be overwritten; it opens read-only with a message
K5: Deleting the shape cache from a file MUST NOT change the model it opens as
K6: Reading a damaged or hostile file MUST end in an error message, never in a crash or a write outside the project
