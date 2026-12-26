---
id: M-ELEC-1.CR-1
target: M-ELEC-1
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Parts and nets as stored (#354)
from: 9c8fb0e9f911
to: b8981e31d4b8
---

## Clauses

@ F3 edit
~ pins: list<Pin> — number, [-name, role-]{+name+} and [-net name-]{+role+} of each pin
@ F5 replace
- rails: list<Net> — named nets such as 5V and GND, with a colour
+ nets: list<Net> — id, name, role (supply, ground or signal) and the pins on it, as designator.number; a merged net keeps the older id
@ F9 insert after F8
+ prefix: string — of the library part, such as R or LDR
@ F10 insert after F9
+ library: string — the ID of the library part

## Files

(none)
