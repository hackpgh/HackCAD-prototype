---
id: A-XCH-1.CR-1
target: A-XCH-1
kind: correction
version: 0.20.5
date: 2026-12-21
issue: "#51"
summary: "as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues"
from: cf6b29d04d0d
to: 81c9af79cc11
---

## Clauses

@ K1 edit
~ An exporter MUST NOT change the document, read the clock or write to disk; it returns [-bytes-]{+bytes, and a writer that knows no format puts the files of one export on the disk, all or none+}

## Files

(none)
