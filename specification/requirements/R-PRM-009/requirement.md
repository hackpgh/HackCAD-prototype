---
id: R-PRM-009
title: Project and part scopes
status: active
version: 0.9.1
rev: 1
page: REQ.PRM
slot: reqs
order: 9
source: [F-PRM-2.C1, F-PRM-2.C2, F-PRM-2.AC1]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-003]
design: [SCR-PARAM-01.E4, SCR-PARAM-01.S4]
hash: 56dfe635e8b9
pins: [specification@0.10.15]
refs: [A-DOC-1, A-PRM-1, A-UI-1]
---

C1: A-PRM-1 MUST keep each parameter in one of the scopes project, part, printer, material or template.
C2: A-PRM-1 MUST look a plain name up in the part that holds the formula first, and then in the project.
C3: A-PRM-1 MUST let a part use names that the project or another part uses as well, each with its own value.
C4: A-PRM-1 MUST NOT let a project parameter, or one part, use another part's parameters, and name the part that has the name in the refusal.
C5: A-DOC-1 MUST create new parameters in the project scope unless a part is chosen.
C6: A-DOC-1 MUST move a parameter between the project and a part on request, when no use loses its value by it, and otherwise name the uses that would.
C7: A-UI-1 MUST list the project scope first, then one heading per part that has parameters of its own, then Printer, Material and Library parts.
C8: A-UI-1 MUST show on a part's parameter that it is used instead of the project's value of the same name.
C9: A-PRM-1 MUST refuse to add, rename or move a parameter when a formula would lose its value by it, and name the places, only the first three and how many more there are when there are more than four.
C10: A-PRM-1 MUST refuse to move or rename a parameter when a name in a formula would then stand for another parameter.
C11: A-PRM-1 MUST refuse a formula that goes round in a circle through parameters of several scopes, and show the circle.
C12: A-DOC-1 MUST delete a part's own parameters together with the part, as one undo step.
V1: Two parts and the project each define boss_h; each formula's result is read.
