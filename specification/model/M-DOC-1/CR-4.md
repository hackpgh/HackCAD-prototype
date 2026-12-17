---
id: M-DOC-1.CR-4
target: M-DOC-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 275d91a23a40
to: 58ce1ec31fbe
---

## Clauses

@ F2 edit
~ formatVersion: int — version of the file [-format;-]{+format, 2 in this HackCAD;+} older files are migrated on open{+ and a newer one opens only after the member agrees+}
@ F12 insert after F11
+ namingVersion: int — the version of the rules by which faces and edges are named (`naming` in the manifest); stored names of an older rule are upgraded on open

## Files

(none)
