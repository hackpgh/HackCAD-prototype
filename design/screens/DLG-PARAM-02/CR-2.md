---
id: DLG-PARAM-02.CR-2
target: DLG-PARAM-02
kind: correction
version: 0.6.1
date: 2026-12-15
issue: "#21"
summary: "as built (#21): the list of other parameters leaves out those that would make a circle"
pins: [definition@0.4.0]
from: 10121c0cda40
to: ac6597de3b19
---

## Clauses

@ E3 edit
~ Another parameter | a list of parameters of the same [-kind-]{+kind, without those that would make a circle+} | enabled when one is picked

## Files

(none)
