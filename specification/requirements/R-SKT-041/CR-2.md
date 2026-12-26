---
id: R-SKT-041.CR-2
target: R-SKT-041
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: The list of references names each source, Library part for a part shape (#354)
from: 030cc6f03ad0
to: efad4f944872
---

## Clauses

@ meta.source
- [F-SKT-10.C4, F-SKT-10.C5, F-SKT-10.AC4, F-SKT-10.AC5]
+ [F-SKT-10.C4, F-SKT-10.C5, F-SKT-10.AC4, F-SKT-10.AC5, F-SKT-10.AC6]
@ C12 edit
~ A-UI-1 MUST list the references of the open sketch by name, hidden ones too, each with what C6, C7 and C8 [-offer.-]{+offer and with its source: the other sketch's name and "linked", "Library part" for the shape of a library part (R-LIB-019), or "Source lost".+}

## Files

(none)
