---
id: A-KERN-1.CR-1
target: A-KERN-1
kind: correction
version: 0.3.3
date: 2026-12-14
issue: 4
summary: "as built (#4): the library contains Open CASCADE's viewer modules, HackCAD does not load them"
from: c62524c4d15a
to: 1278b3c9696d
---

## Clauses

@ K4 edit
~ OCCT MUST be linked dynamically on the [-desktop-]{+desktop,+} and [-built-]{+HackCAD+} [-without-]{+MUST NOT load+} its viewer modules

## Files

(none)
