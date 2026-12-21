---
id: F-PRM-4.CR-1
target: F-PRM-4
kind: clarification
version: pending
date: 2026-12-20
issue: "#292"
summary: "as built: shell, draft, split, fit, edge profile, conditions and final-result acceptance criteria made measurable (#292)"
from: bedd009476fd
to: e84deb286474
---

## Clauses

@ AC4 insert after AC3
+ Every feature panel ends with the row Only when: Always, each yes/no parameter as "name = yes" and "name = no", and New yes/no parameter (UC-1).
@ AC5 insert after AC4
+ Only when on a step's menu in the history opens its panel at that row; on a sketch, or a step with no panel, it is disabled and gives the reason (UC-1).
@ AC6 insert after AC5
+ A step that is off is grey in the history and the model tree, and hovering it says "Off: only when magnets = yes"; its panel says "Off at the moment" while the condition is not met (UC-1).
@ AC7 insert after AC6
+ A step suppressed by hand stays Suppressed whatever its condition says, and its hover text says so (UC-1).
@ AC8 insert after AC7
+ A step that needs geometry of an off step is not built, with the reason "because the step is off", and is not an error (UC-1).
@ AC9 insert after AC8
+ Deleting the parameter with a replacement moves the condition to the other parameter; deleting it by its value removes the condition when it was met and leaves the step suppressed when it was not (UC-2).

## Files

(none)
