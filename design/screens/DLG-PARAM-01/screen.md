---
id: DLG-PARAM-01
title: New parameter
status: active
version: 0.8.6
rev: 2
area: PARAM
serves: [F-PRM-1]
satisfies: [F-PRM-1.AC3]
over: SCR-PARAM-02
source: [SRC-15#p39, SRC-18#p4, SRC-18#p5]
maturity: draft
hash: e2fec8236b13
pins: [definition@0.4.3]
---

E1: Question | "r_side is new. Value?" | directly under the value field
E2: Value field | pre-filled with the size the field had before | accepts a number, a unit or a formula; for Make parameter it is a text, because the size does not change, with "3 sizes will use it" below it when there are several
E3: Name field | shown for Make parameter: the suggested name, such as corner_radius from "Corner radius" | editable
E4: Create and Cancel | fixed labels | Create is the default; Cancel returns to the field; without a value or a name it says "Give r_side a value first" or "Give it a name first"
S1: state name taken: → "wall exists already (2 mm)", with Use it and Pick another name; Use it is disabled with the reason when that is another kind of value
S2: state name not allowed: → what is wrong, with a suggestion: "A name starts with a letter A to Z. You could use walls"
S3: state several new names: the formula has more than one → one row per name
I1: Enter creates and accepts the field; Esc returns to the field unchanged
A1: focus moves to the first value, then back to the next field of the tool
