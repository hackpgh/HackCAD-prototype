---
id: F-PRM-4
title: Conditional features
status: active
version: pending
rev: 1
page: FEAT.PRM
slot: features
order: 4
source: [SRC-15#p21, SRC-15#p22, SRC-15#p29, SRC-18#p31, SRC-18#p32, SRC-25#p12]
requires: [F-PRM-1, F-HIST-1]
hash: e84deb286474
refs: [UC-1, UC-2]
---

G1: One model serves members who want an option and members who do not.
C1: Should: make any feature depend on a yes/no parameter (TU-4).
C2: Should: offer the condition on every feature in the same way (UF-68).
C3: Should: keep a switched-off feature visible in the history, greyed, with its condition readable (TU-4, UF-68).
AC1: With the magnet holes conditional on magnets = yes, the bin has eight holes; with magnets = no it has none (UC-1). (SRC-25#p12, step 11)
AC2: The switched-off feature is still in the history, greyed, and shows "magnets = yes" as its condition (UC-1). (SRC-25#p12, step 11)
AC3: Switching magnets back to yes restores the same eight holes (UC-1).
AC4: Every feature panel ends with the row Only when: Always, each yes/no parameter as "name = yes" and "name = no", and New yes/no parameter (UC-1).
AC5: Only when on a step's menu in the history opens its panel at that row; on a sketch, or a step with no panel, it is disabled and gives the reason (UC-1).
AC6: A step that is off is grey in the history and the model tree, and hovering it says "Off: only when magnets = yes"; its panel says "Off at the moment" while the condition is not met (UC-1).
AC7: A step suppressed by hand stays Suppressed whatever its condition says, and its hover text says so (UC-1).
AC8: A step that needs geometry of an off step is not built, with the reason "because the step is off", and is not an error (UC-1).
AC9: Deleting the parameter with a replacement moves the condition to the other parameter; deleting it by its value removes the condition when it was met and leaves the step suppressed when it was not (UC-2).
