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
<!-- file: prose.md -->
Reads and writes `.hackcad` files and the recovery journal. A `.hackcad` file is a zip with versioned JSON: `manifest.json` (format version, app version, units, thumbnail), `document.json` (parameters, parts, features, sketches, assemblies, drawings), `library/` (copies of the library templates used, so the project opens offline), an optional `cache/` of shapes, and `thumb.png` (SRC-15#p48).

The JSON is written with a stable key order and one feature per array entry, so designs diff well in git. Fields this version does not know are kept and written back, so a newer file survives an older app. Every format change ships one pure function, `migrate_vN_to_vN+1`, and opening an old file runs the chain (SRC-15#p48).

The journal is a separate file that receives each committed command as it happens. After a crash the app reopens the last saved or autosaved project and replays the journal; autosave runs every 60 seconds (SRC-15#p57). The same JSON reader serves profiles and library templates.

The sources name no JSON or zip library. Assumed: a small JSON reader and writer in the core, since stable order and unknown fields need one anyway, and zlib (already pulled in by lib3mf) for the zip.
