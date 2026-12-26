---
id: R-APP-004
title: The .hackcad file
status: active
version: 0.20.11
rev: 2
page: REQ.APP
slot: reqs
order: 4
source: [F-APP-1.C1, F-APP-1.C6, F-APP-1.AC1, F-APP-1.AC5, SRC-15#p48]
constrained_by: [A-FILE-1, M-DOC-1]
design: [UC-SHELL-10]
requires: [R-APP-001]
hash: 0c3fc0318f78
refs: [A-FILE-1]
pins: [specification@0.21.1]
---

C1: A-FILE-1 MUST write a project as one zip file with the extension `.hackcad`, holding `manifest.json`, `document.json`, `library/` and, when available, `thumb.png` and `cache/`.
C2: A-FILE-1 MUST put the format version, app version, units and thumbnail reference in `manifest.json`, and parameters, parts, features, sketches, assemblies and drawings in `document.json`.
C3: A-FILE-1 MUST store a copy of every library template the project uses in `library/`, and open the project from those copies alone.
C4: A-FILE-1 MUST open a file whose `cache/` is missing, damaged or out of date, and rebuild the shapes from `document.json`.
C5: A-FILE-1 MUST refuse a file that is not a zip, or lacks a readable `manifest.json` or `document.json`, with a message naming the file and the missing part, and MUST NOT change the file.
C6: A-FILE-1 MUST reject any archive entry whose path is absolute or leaves the archive, and stop reading when the unpacked JSON exceeds 1 GB.
C7: A-FILE-1 MUST refuse an archive that has two entries with the same name, is split, or is larger than 4 GB.
C8: A-FILE-1 MUST store its own entries without compression, and read entries packed with deflate as well.
V1: A saved and reopened project has the same document text and body volumes.
