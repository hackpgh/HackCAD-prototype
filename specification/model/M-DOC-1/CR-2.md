---
id: M-DOC-1.CR-2
target: M-DOC-1
kind: correction
version: 0.4.5
date: 2026-12-14
issue: "#8"
summary: "as built (#8): a file's name is the name of its project"
from: 61416cdbfd5e
to: f9fa67c048ce
---

## Clauses

@ F4 replace
- name: string — shown on the start screen and in title blocks
+ name: string · optional — what a project without a file is called, kept with its recovery data; once it has a file, the file name without its ending is the name everywhere

## Files

(none)
