---
id: F-DRW-1.CR-3
target: F-DRW-1
kind: clarification
version: 0.12.1
date: 2026-12-25
issue: "#354"
summary: AC5 and AC6 measurable from the built sheets (#354)
from: cea0f09e7310
to: 7e5a8b3637ad
---

## Clauses

@ AC5 edit
~ A dimension whose edge is gone is [-shown-]{+not+} [-for-]{+removed:+} [-review-]{+it stays on the sheet in amber with its last value,+} and [-not-]{+offers+} [-removed-]{+another+} [-silently-]{+edge+} [-(UC-2)-]{+or+} [-(SRC-16#p18).-]{+Remove (SRC-16#p18) (UC-2).+}
@ AC6 replace
- The title block is filled in from what the project already knows (UC-1) (SRC-15#p11, UC-05 step 4).
+ The title block is filled in with the part names, the material when all parts share one stock, the scale, units, general tolerance, drawn by, date and sheet number; a cell the member typed keeps the typed text (SRC-15#p11, UC-05 step 4) (UC-1).

## Files

(none)
