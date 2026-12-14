---
id: F-PRM-4
title: Conditional features
status: active
version: 0.2.0
rev: 0
page: FEAT.PRM
slot: features
order: 4
source: [SRC-15#p21, SRC-15#p22, SRC-15#p29, SRC-18#p31, SRC-18#p32, SRC-25#p12]
requires: [F-PRM-1, F-HIST-1]
hash: bedd009476fd
---

G1: One model serves members who want an option and members who do not.
C1: Should: make any feature depend on a yes/no parameter (TU-4).
C2: Should: offer the condition on every feature in the same way (UF-68).
C3: Should: keep a switched-off feature visible in the history, greyed, with its condition readable (TU-4, UF-68).
AC1: With the magnet holes conditional on magnets = yes, the bin has eight holes; with magnets = no it has none (UC-1). (SRC-25#p12, step 11)
AC2: The switched-off feature is still in the history, greyed, and shows "magnets = yes" as its condition (UC-1). (SRC-25#p12, step 11)
AC3: Switching magnets back to yes restores the same eight holes (UC-1).
