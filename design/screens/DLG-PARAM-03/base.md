---
id: DLG-PARAM-03
title: Paste a parameter set
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-2]
satisfies: [F-PRM-2.AC4]
over: SCR-PARAM-01
source: [SRC-15#p39, SRC-18#p6]
maturity: draft
hash: d89a0f5ca6de
pins: [definition@0.2.0]
---

E1: Heading | "Add 2 parameters from Gridfinity" | the set's name and count
E2: Rows | each name with its value | in the order of the set
E3: Choice on a clash | Keep mine · Use theirs · Add as a new name | shown on a name that already exists with another value; Keep mine is selected
E4: Group | the group the parameters go into | pre-filled with the set's name
E5: Add and Cancel | fixed labels | Add brings in the whole set at once
S1: state missing name: a formula uses a name that is in neither project → the row says "Needs wall; it will be added as the number 1.2"
S2: state same already: every name and value exists → "You already have all of these"; Add is disabled
I1: entry: Paste set, or Copy set ▸ To another project
A1: each clash is a labelled group of three options
<!-- file: prose.md -->
The preview of a pasted set, where clashes of names are settled before anything is added.
