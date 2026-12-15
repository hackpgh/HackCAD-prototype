---
id: DLG-HELP-02.CR-2
target: DLG-HELP-02
kind: revision
version: 0.4.9
date: 2026-12-14
issue: "#11"
summary: "as built (#11): the preview's system lines read as the report is posted (App, System, Graphics, Workspace under ### System); S7 server error state added"
pins: [definition@0.3.2]
from: 2bb7c849a3fc
to: ee482e182a6c
---

## Clauses

@ S6 insert after S5
+ state checking: → "Checking the token with GitHub…"; the token field is locked meanwhile
@ S7 insert after S6
+ state repository not found: → "Can't find ‹repository›, or this token can't see it"; nothing is stored

## Files

(none)
