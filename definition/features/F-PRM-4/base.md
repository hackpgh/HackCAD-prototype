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
<!-- file: prose.md -->
**Problem.** Some members want magnets in their storage bins and some do not. Two copies of the model drift apart.

**Change.** Any feature can have a condition: it is built only when a yes/no parameter says so. With magnets = yes the bin has its eight magnet holes; with magnets = no they are gone.

A switched-off feature stays in the history, greyed, and shows its condition, so nobody wonders where the holes went.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Offer an option on a part
---

**Actor.** A member publishing a part that others will adjust.

**Precondition.** The optional feature exists, and so does a yes/no parameter.

**Goal.** Let one switch add or remove the option.

**Outcome.** The feature appears and disappears with the parameter, and the history explains why.
