---
id: R-PRM-011
title: Copy a set of parameters between projects
status: active
version: 0.9.1
rev: 1
page: REQ.PRM
slot: reqs
order: 11
source: [F-PRM-2.C5, F-PRM-2.AC4]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-009]
design: [DLG-PARAM-03, SCR-PARAM-01.E5]
hash: 07cbded59a67
pins: [specification@0.10.28]
refs: [A-DOC-1, A-PRM-1, A-UI-1]
---

C1: A-UI-1 MUST copy a group, or the selected parameters, with Copy set, and add them to another project with Paste set.
C2: A-PRM-1 MUST write the set as text that holds the set's name and each parameter's name, formula, kind and unit.
C3: A-PRM-1 MUST add for a copied formula the parameters it uses that are in neither the set nor the target, as plain values, and name them before they are added.
C4: A-UI-1 MUST ask for each name that exists in the target with another value: Keep mine, which is preselected, Use theirs, or Add as a new name, with _2 suggested.
C5: A-PRM-1 MUST use a new name in the formulas of the set as well.
C6: A-DOC-1 MUST add the set in a group named after it, as one undo step, with no link to the source project.
C7: A-PRM-1 MUST refuse text that is not a parameter set, and change nothing.
C8: A-PRM-1 MUST treat names that differ only in capitals as the same name, and leave out a parameter that the target has with the same kind and value.
C9: A-PRM-1 MUST keep the size of each value when the two projects have different units.
C10: A-PRM-1 MUST write a value from the printer, the stock or a library part into the copied formulas as a plain value when the target does not have it, and name it before anything is added.
C11: A-PRM-1 MUST use the target's own parameter for a name that a copied formula uses and the set does not hold, and name it before anything is added.
C12: A-PRM-1 MUST refuse to add a set when a formula of the target would lose its value or go round in a circle by it, and change nothing.
C13: A-PRM-1 MUST refuse to copy parameters as one set when the same name stands for two different ones in it.
V1: A set with a formula, a missing name and a clash is pasted, and the target's values are read.
