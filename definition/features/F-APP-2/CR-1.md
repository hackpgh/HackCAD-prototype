---
id: F-APP-2.CR-1
target: F-APP-2
kind: clarification
version: 0.4.6
date: 2026-12-17
issue: "#221"
summary: "definition audit: F-SKT-5 AC5 and AC8 as built (first way at once, others beside; slowest clash 4.7 s), F-APP-5 AC5 at wide letters, F-APP-2 AC4 measured (#221)"
from: ab076488f3ca
to: e6e6991905fc
---

## Clauses

@ AC4 replace
- Autosave never interrupts a drag or a typed value (UC-2).
+ Autosave never interrupts a drag or a typed value: while a recovery copy is being written, a change is held up by no more than 5 ms in an optimised build (UC-2).

## Files

(none)
