---
id: SCR-ELEC-09
title: Electronics design check
status: active
version: pending
rev: 3
area: ELEC
source: [SRC-23#p12, SRC-19#p21, SRC-24#p20, SRC-27#p20, SRC-15#p28]
serves: [F-ELEC-7, F-ELEC-9 (E5)]
satisfies: [F-ELEC-7.AC1, F-ELEC-7.AC2, F-ELEC-7.AC3, F-ELEC-7.AC4, F-ELEC-9.AC3]
maturity: draft
hash: 2cb488e10365
pins: [definition@0.12.4]
refs: [SCR-ELEC-03]
---

E1: Result list | the last check | errors (red), warnings (amber), what was not checked, and passes (green), each with one sentence and the name of the module
E2: E-stop row | each emergency stop | "The E-stop breaks the mill's power through the relay." or "It must cut motor power itself, or through a relay."; without an emergency stop the row reads "Not checked"
E3: Battery checklist | each battery | "Protected cell", "Fuse fitted", "No sharp edges near the pocket", each to be ticked
E4: Cable row | each cable | a bend that is too tight with both radii, a part that the cable goes through, and what is missing to check it
E5: Clearance row | each module inside a body, and each of its ports | "3 mm clear around every part" and "USB port lines up with the side hole"; an error "Touches a part or cuts into it"; warnings for a gap that is too small, a port off the middle of its hole by more than 1 mm, and a wall without a hole before a port. A module that is in no case reads "Not checked"
E6: Cable chain | the moving cable | length, links, bend radius and the travel it covers
E7: Limits | the last check | "This check helps you to find mistakes. It does not certify a machine.", and what was not looked at
S1: state not run: → the check runs as soon as Design check is clicked, so this state is not shown
S2: state all clear: → "No problems found.", followed by how many things could not be checked
S3: state checklist open: a battery is not confirmed → amber "Battery: 1 of 3 points confirmed"
S4: state out of date: the project changed since the check → "Out of date: something changed since this check." with "Run again"
I1: entry: Design check in the Electronics tools with the 3D view open and a module, a circuit or a battery in the project; with a board open the same tool checks the board (SCR-ELEC-03)
I2: clicking a row selects the module and zooms to the place
I3: ticking a battery point records it in the project; changing the battery clears the ticks
A1: rows give their level as a word ("Error", "Warning", "Not checked", "OK") as well as a colour
