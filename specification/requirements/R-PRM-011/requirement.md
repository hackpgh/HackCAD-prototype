---
id: R-PRM-011
title: Copy a set of parameters between projects
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 11
source: [F-PRM-2.C5, F-PRM-2.AC4]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-009]
design: [DLG-PARAM-03, SCR-PARAM-01.E5]
hash: 2e272bf9683d
pins: [specification@0.5.0]
---

C1: A-UI-1 MUST copy a group, or the selected parameters, with Copy set, and add them to another project with Paste set.
C2: A-PRM-1 MUST write the set as text that holds the set's name and each parameter's name, formula, kind and unit.
C3: A-PRM-1 MUST add for a copied formula the parameters it uses that are in neither the set nor the target, as plain values, and name them before they are added.
C4: A-UI-1 MUST ask for each name that exists in the target with another value: Keep mine, which is preselected, Use theirs, or Add as a new name, with _2 suggested.
C5: A-PRM-1 MUST use a new name in the formulas of the set as well.
C6: A-DOC-1 MUST add the set in a group named after it, as one undo step, with no link to the source project.
C7: A-PRM-1 MUST refuse text that is not a parameter set, and change nothing.
V1: A set with a formula, a missing name and a clash is pasted, and the target's values are read.
