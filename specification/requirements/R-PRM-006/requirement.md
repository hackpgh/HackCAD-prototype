---
id: R-PRM-006
title: Type a name in any number field
status: active
version: 0.10.10
rev: 1
page: REQ.PRM
slot: reqs
order: 6
source: [F-PRM-1.C1, F-PRM-1.C3, F-PRM-1.AC3]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-PRM-002, R-PRM-003]
design: [SCR-PARAM-02, DLG-PARAM-01, FL-PARAM-01, UXR-PARAM-001]
hash: 33657c9d2ce2
pins: [specification@0.10.15]
refs: [A-DOC-1, A-UI-1]
---

C1: A-UI-1 MUST use one value field for every number in the application, which accepts numbers, units, formulas and parameter names, with or without a leading =.
C2: A-UI-1 MUST list the parameters that match the name being typed, with their values, those that begin with the typed letters first, and insert the chosen one on Tab, Enter or a click.
C3: A-UI-1 MUST show the result of a formula while it is being typed, and let the model preview it.
C4: A-UI-1 MUST ask "‹name› is new. Value?" under the field when Enter is pressed on a formula with an unknown name, with the field's former value filled in.
C5: A-DOC-1 MUST create the parameter in the project scope and set the field, as one undo step, when the value is given.
C6: A-UI-1 MUST ask for each unknown name in a formula that has several.
C7: A-DOC-1 MUST create nothing when the question is left with Esc.
C8: A-UI-1 MUST show under the field why a text is refused, and keep the text.
C9: A-UI-1 MUST return to the field, with its text kept, when the question is left with Esc.
C10: A-UI-1 MUST make no parameter and ask nothing when a field with an unknown name is left without Enter, and keep the text with the reason under it.
V1: =r_corner is typed in a sketch dimension, an extrude distance and a pattern count; a new and a known name are used in each.
