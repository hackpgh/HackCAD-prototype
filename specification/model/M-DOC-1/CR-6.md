---
id: M-DOC-1.CR-6
target: M-DOC-1
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: The document holds the machine, the print settings and one variant table (#354)
from: 0abf7b8fd94e
to: 5bbac461cace
---

## Clauses

@ F14 insert after F13
+ machine: map · optional — the machine that parts of a machining project are made on, with a copy of its values
@ F15 insert after F14
+ print: map · optional — the filament of each slot, per body its slot, face slots, quantity, process and orientation, and the packed plates
@ R2 edit
~ [-parameterSets:-]{+variants:+} → M-PRM-2 [-(0..*)-]{+(0..1)+} — [-copied-]{+the+} [-sets-]{+table+} [-and-]{+of+} [-variant tables-]{+variants+}

## Files

(none)
