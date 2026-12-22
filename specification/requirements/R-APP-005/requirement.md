---
id: R-APP-005
title: Saving is stable, complete and safe
status: active
version: 0.4.2
rev: 1
page: REQ.APP
slot: reqs
order: 5
source: [F-APP-1.AC4, F-APP-1.C5, SRC-15#p48]
constrained_by: [A-FILE-1]
design: [UC-SHELL-10.X1]
requires: [R-APP-004]
hash: 7850acb4090d
refs: [A-FILE-1]
pins: [specification@0.20.18]
---

C1: A-FILE-1 MUST write JSON with a fixed key order, one array entry per feature, UTF-8 and line feeds, so that the same document always gives byte-identical `document.json`.
C2: A-FILE-1 MUST write numbers so that reading them back gives the identical value, with a point as the decimal sign in every system language.
C3: A-FILE-1 MUST keep every field and archive entry it does not recognise, and write it back unchanged in its place.
C4: A-FILE-1 MUST write to a temporary file in the same folder and replace the project file only when the temporary file is complete.
C5: A-FILE-1 MUST leave the existing project file unchanged when saving fails, and report the reason (disk full, locked, no permission).
C6: A-FILE-1 MUST keep the access rights of the project file, and write to the file that a link leads to.
V1: Changing one feature changes only that feature's entry.
