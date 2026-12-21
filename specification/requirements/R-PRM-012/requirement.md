---
id: R-PRM-012
title: A condition switches a feature on and off
status: active
version: 0.19.14
rev: 1
page: REQ.PRM
slot: reqs
order: 12
source: [F-PRM-4.C1, F-PRM-4.AC1, F-PRM-4.AC3]
constrained_by: [A-DOC-1, A-EVAL-1, A-PRM-1]
requires: [R-PRM-003]
hash: 82e1bd05e3eb
pins: [specification@0.19.16]
refs: [A-DOC-1, A-EVAL-1, A-PRM-1]
---

C1: A-DOC-1 MUST store on any feature an optional condition made of a yes/no parameter and the wanted value yes or no.
C2: A-EVAL-1 MUST build the feature only when the condition is met, and otherwise pass the model on as if the feature were suppressed.
C3: A-EVAL-1 MUST keep the feature's settings and references while it is off, and build the same result when it is on again.
C4: A-EVAL-1 MUST mark as "not built, because ‹feature› is off" a later feature that needs geometry of a feature that is off, and not report it as an error.
C5: A-PRM-1 MUST refuse a parameter that is not yes/no as a condition.
C6: A-EVAL-1 MUST keep a feature off that the member has suppressed, whatever its condition says.
C7: A-PRM-1 MUST count a condition as a use of its parameter, and on replacement by its value remove the condition when it was met and suppress the feature when it was not; on replacement by another parameter, that parameter becomes the condition.
V1: The magnet holes are switched off and on again, and the volumes and the names of the faces are compared.
