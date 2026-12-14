---
id: DLG-PARAM-01
title: New parameter
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1]
satisfies: [F-PRM-1.AC3]
over: SCR-PARAM-02
source: [SRC-15#p39, SRC-18#p4, SRC-18#p5]
maturity: draft
hash: 3ebb4ce513ac
pins: [definition@0.2.0]
---

E1: Question | "r_side is new. Value?" | directly under the value field
E2: Value field | pre-filled with the size the field had before | accepts a number, a unit or a formula
E3: Name field | shown for Make parameter: the suggested name, such as corner_radius from "Corner radius" | editable
E4: Create and Cancel | fixed labels | Create is the default; Cancel returns to the field
S1: state name taken: → "wall exists already (2 mm)", with Use it and Pick another name
S2: state name not allowed: → "Names start with a letter and use letters, numbers and _", with a suggestion
S3: state several new names: the formula has more than one → one row per name
I1: Enter creates and accepts the field; Esc returns to the field unchanged
A1: focus moves to the first value, then back to the next field of the tool
<!-- file: prose.md -->
The small question that turns an unknown name into a parameter without leaving the field.
