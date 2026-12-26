---
id: F-LIB-2.CR-1
target: F-LIB-2
kind: clarification
version: 0.12.1
date: 2026-12-25
issue: "#354"
summary: AC6 measurable, AC8 from the built footprint; requires the fits a footprint cuts with (#354)
from: aa487f33477e
to: bf40c351f0fa
---

## Clauses

@ meta.requires
- [F-LIB-1, F-FEAT-5, F-FEAT-6]
+ [F-LIB-1, F-FEAT-5, F-FEAT-6, F-FEAT-8]
@ AC6 edit
~ The Shapeoko 3 XL inserted as a reference shows its travel [-envelope-]{+as+} [-(UC-2)-]{+a see-through dashed box and names the bodies that reach into it+} (SRC-23#p5, step [-3).-]{+3) (UC-2).+}
@ AC8 insert after AC7
+ A footprint cuts its holes with the gap of the chosen fit, leaves out a hole that is already there, and says how many holes miss the body (UC-1).

## Files

(none)
