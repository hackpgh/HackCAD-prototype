---
id: DLG-PARAM-03
title: Paste a parameter set
status: active
version: 0.7.1
rev: 2
area: PARAM
serves: [F-PRM-2]
satisfies: [F-PRM-2.AC4]
over: SCR-PARAM-01
source: [SRC-15#p39, SRC-18#p6]
maturity: draft
hash: 26f8d137f8dc
pins: [definition@0.4.0]
refs: [SCR-PARAM-01]
---

E1: Heading | "Add 2 parameters from Gridfinity" | the set's name and count
E2: Rows | each name with its value | in the order of the set
E3: Choice on a clash | Keep mine · Use theirs · Add as a new name, below each other, with a field for the new name | shown below a name that already exists with another value; Keep mine is selected
E4: Group | the group the parameters go into | pre-filled with the set's name
E5: Add and Cancel | fixed labels | Add brings in the whole set at once
S1: state missing name: a formula uses a name that is in neither project → a line below the rows says "Needs wall; it will be added as the number 1.2"
S2: state same already: every name and value exists → "You already have all of these"; Add is disabled
S3: state clash: the project has the name with another value → the row says "Yours is 25 mm"; grid_2 is suggested as the new name
S4: state own name: a formula uses a name that the project has and the set does not bring → a line below the rows says "Uses the wall of this project"
S5: state not here: a formula uses a value of a printer or stock that the project does not have → a line below the rows says "printer.slip is not in this project; formulas get its value 0.2 mm instead"
S6: state refused: the set cannot be added with these choices → the reason is above the buttons; Add is disabled
I1: entry: Paste set in SCR-PARAM-01
A1: each clash is a labelled group of three options
