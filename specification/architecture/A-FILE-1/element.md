---
id: A-FILE-1
title: Project file format
status: active
version: 0.10.15
rev: 2
page: ARCH.1
slot: elements
order: 8
level: component
realizes: [F-APP-1, F-APP-2]
hash: 17728b311bd9
refs: [A-EVAL-1]
---

P1: provides: `read(path)` and `write(path, document)` — a whole project, with problems listed by field
P2: provides: `migrate(json)` — the chain of version steps up to the current format
P3: provides: journal — append a command, list the commands since a save, and clear
P4: provides: shape cache — store and fetch a shape by its input hash; not built, it comes with A-EVAL-1
P5: provides: JSON reader and writer with stable key order and unknown fields kept
P6: provides: the version of the rules for names (`naming` in the manifest) and the step that turns the stored names of an older rule into those of this one, for the document and for each line of the journal
K1: Saving MUST write a temporary file and then replace the target, so a crash never leaves a half-written project
K2: Saving an unchanged document twice MUST give byte-identical JSON
K3: Unknown fields MUST be preserved on save at every level of the document
K4: A file with a newer format version MUST open only after the member confirms, and MUST keep its format version and everything unknown when it is saved
K5: Deleting the shape cache from a file MUST NOT change the model it opens as
K6: Reading a damaged or hostile file MUST end in an error message, never in a crash or a write outside the project
K7: An older file MUST open with every reference whole: a file of format version 1 gains the rules of version 2 on opening, and its stored names are upgraded step by step
