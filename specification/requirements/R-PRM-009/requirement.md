---
id: R-PRM-009
title: Project and part scopes
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 9
source: [F-PRM-2.C1, F-PRM-2.C2, F-PRM-2.AC1]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-003]
design: [SCR-PARAM-01.E4, SCR-PARAM-01.S4]
hash: fe90eef82cea
pins: [specification@0.5.0]
---

C1: A-PRM-1 MUST keep each parameter in one of the scopes project, part, printer, material or template.
C2: A-PRM-1 MUST look a plain name up in the part that holds the formula first, and then in the project.
C3: A-PRM-1 MUST let a part use names that the project or another part uses as well, each with its own value.
C4: A-PRM-1 MUST NOT let a project parameter, or one part, use another part's parameters, and name the part that has the name in the refusal.
C5: A-DOC-1 MUST create new parameters in the project scope unless a part is chosen.
C6: A-DOC-1 MUST move a parameter between the project and a part on request, when no use loses its value by it, and otherwise name the uses that would.
C7: A-UI-1 MUST list the project scope first, then one heading per part that has parameters of its own, then Printer, Material and Library parts.
C8: A-UI-1 MUST show on a part's parameter that it is used instead of the project's value of the same name.
V1: Two parts and the project each define boss_h; each formula's result is read.
