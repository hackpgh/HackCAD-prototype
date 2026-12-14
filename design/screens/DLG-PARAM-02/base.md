---
id: DLG-PARAM-02
title: Delete a parameter in use
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1]
satisfies: [F-PRM-1.AC7]
over: SCR-PARAM-01
source: [SRC-15#p39, SRC-18#p6]
maturity: draft
hash: 6d20ab41fd0a
pins: [definition@0.2.0]
---

E1: Question | "wall is used in 10 places. What should replace it?" | names the parameter and the count
E2: Its value now | "2 mm, as a plain number" | the first choice and the default
E3: Another parameter | a list of parameters of the same kind | enabled when one is picked
E4: Places list | each use | collapsed; a click highlights the use
E5: Replace and delete, Cancel | fixed labels | the first deletes the parameter and puts the choice in its place
S1: state not in use: → the dialog does not open; the parameter is deleted at once
S2: state no other parameter: → E3 is disabled with "No other length to use"
I1: entry: Delete on a row that is in use
I2: one undo restores the parameter and every use
A1: focus starts on the first choice; the destructive button names its action
<!-- file: prose.md -->
The question before a parameter in use is deleted. The first choice never changes the model.
