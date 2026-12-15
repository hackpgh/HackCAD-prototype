---
id: M-DOC-1.CR-3
target: M-DOC-1
kind: correction
version: 0.9.1
date: 2026-12-15
issue: "#23"
summary: "as built (#23): the printer is kept as a copy of its values; a part value can be exposed to other parts"
from: f9fa67c048ce
to: 275d91a23a40
---

## Clauses

@ F9 edit
~ printerProfile: string · optional — the printer whose values fill the printer [-scope-]{+scope; its ID and name with a copy of the values, so that the project opens alike elsewhere+}

## Files

(none)
