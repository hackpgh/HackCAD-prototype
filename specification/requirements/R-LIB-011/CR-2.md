---
id: R-LIB-011.CR-2
target: R-LIB-011
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Offline, the start screen shows the built-in and the member's own samples and no sample of the space, after 5 s at most (SRC-45) (#354)
from: 2e01d7ce73d7
to: 76880089b4a1
---

## Clauses

@ meta.source
- [F-LIB-3.AC4, F-LIB-3.C3]
+ [SRC-45, F-LIB-3.AC7, F-LIB-3.AC4, F-LIB-3.C3]
@ C6 replace
- A-UI-1 MUST show only built-in samples, the member's own and "Space samples are offline" when the space library cannot be reached.
+ A-UI-1 MUST show on the start screen, when the space folder cannot be reached or has not answered within 5 s, the built-in samples, the member's own samples and "Space samples are offline", and no sample of the space.

## Files

(none)
