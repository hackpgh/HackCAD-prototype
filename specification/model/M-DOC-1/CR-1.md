---
id: M-DOC-1.CR-1
target: M-DOC-1
kind: correction
version: 0.4.4
date: 2026-12-14
issue: 7
summary: "as built (#7): three units, types added by a space, and the type one is based on"
from: 9b4a0a986757
to: 61416cdbfd5e
---

## Clauses

@ F5 edit
~ projectType: [-enum-]{+string+} — woodworking, print3d, [-electronics-]{+electronics, machining,+} or [-machining-]{+the ID of a type a space added+}
@ F7 edit
~ units: enum — [-mm-]{+mm, in_fractions+} or [-in,-]{+in_decimals,+} the default for typing and display
@ F11 insert after F10
+ basedOn: string — the built-in type that projectType is based on, used when this computer does not know projectType

## Files

(none)
