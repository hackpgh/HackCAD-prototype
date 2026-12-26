---
id: F-VIEW-3.CR-1
target: F-VIEW-3
kind: clarification
version: 0.12.1
date: 2026-12-25
issue: "#354"
summary: AC2 measurable, AC4 from the built section view (#354)
from: dde6b65c24db
to: f49fbfafa233
---

## Clauses

@ AC2 replace
- Moving the section plane updates the view while it is being dragged (UC-1).
+ While the section plane is dragged through a model of 500,000 triangles, the slice follows at 30 frames per second or more on the hardware floor (UC-1).
@ AC4 insert after AC3
+ A section can be placed on the front, top or right plane or on a picked flat face, moved by its arrow or a typed offset, and flipped to show the other half (UC-1).

## Files

(none)
