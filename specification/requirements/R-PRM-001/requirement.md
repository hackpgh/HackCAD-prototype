---
id: R-PRM-001
title: Names, values and formulas
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 1
source: [F-PRM-1.C1, F-PRM-1.C2, F-PRM-1.C7, F-PRM-1.AC1, F-PRM-1.AC2]
constrained_by: [A-DOC-1, A-PRM-1]
hash: 85db2fc23994
pins: [specification@0.5.0]
---

C1: A-PRM-1 MUST accept a name that starts with a letter A–Z or a–z and continues with letters, digits and _, up to 64 characters, and refuse any other with the reason.
C2: A-PRM-1 MUST refuse as a name the words yes and no and the units mm, cm, m, in, ft, mil and deg, and a name that differs only in capitals from another one of the same scope.
C3: A-PRM-1 MUST evaluate formulas made of numbers, parameter names, + − * /, a leading minus and parentheses, with * and / before + and −, and equal operators from left to right.
C4: A-PRM-1 MUST hold a parameter's value as a length, an angle, a plain number or yes/no.
C5: A-PRM-1 MUST read `1 3/8` and, as the whole content of a field, `1-3/8` as one and three eighths.
C6: A-PRM-1 MUST keep the text of a formula as it was typed, and calculate with double precision without rounding.
C7: A-PRM-1 MUST report for text that it cannot read the position of the first character at fault, and for a division by zero the message "This divides by zero".
C8: A-PRM-1 MUST keep the former value in force when a new formula is refused.
C9: A-DOC-1 MUST store for each parameter its name, formula, kind, scope, group and order, and record each change as one undo step.
V1: A table of formulas is evaluated and compared with values worked out by hand.
