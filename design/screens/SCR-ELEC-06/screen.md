---
id: SCR-ELEC-06
title: Wiring list
status: active
version: pending
rev: 5
area: ELEC
source: [SRC-19#p9, SRC-22#p18, SRC-23#p12, SRC-24#p21, SRC-27#p20, SRC-18#p38]
serves: [F-ELEC-6, F-ELEC-7 (E6 S4)]
satisfies: [F-ELEC-6.AC1, F-ELEC-6.AC2, F-ELEC-6.AC5]
maturity: draft
hash: 24e932c036ce
pins: [definition@0.12.4]
---

E1: Connection rows | the connections of the circuit that no board makes | from, to, net, length and "with spare"
E2: Preset | "2-axis stepper controller", "Emulator controls" | wires the parts it recognises in one step
E3: Paste pin list | the clipboard, or a text box | shows what will be added before it is added
E4: Wires in the model | — | thin lines in the net's colour, along the body that both parts are on or straight; the check box Show wires hides them
E5: Total | all rows | "7 connections · 2.9 m with spare", and how many have no length
E6: Cable path | the chosen connection, or the first cable that a joint moves | "Free cable", "Cable chain"; asked for when one end moves, with Thickness, Smallest bend and the points that the cable goes through
E7: Length field | the routed length | typing a value replaces it and marks it "typed", until Work the length out measures it again
S1: state empty: → "Click a pin, then where it goes, or choose a preset."
S2: state preset incomplete: a part the preset needs is missing → "This preset needs 2 stepper drivers. The project has 1." with Add from library, and with Connect them once the part is there
S3: state paste problems: → good lines are ticked, bad ones are listed with a reason: "Line 3: no part called ESP23. Did you mean ESP32?"
S4: state end moves: → "The pan motor moves. How does its cable travel?" with the two choices of E6
I1: entry: Wiring in the Electronics tools
I2: click a pin on a module, then another pin; the row is added; where parts have several pins at one place, a list asks which; Esc drops the first pin, and Esc again ends the tool
I3: a row can be deleted with Delete connection or the Delete key; hovering or choosing a row highlights its wire
I4: exit: the rows appear in the parts list by colour with 10% spare, and in `wiring-list.csv` of the export by process
A1: pins can be picked by name from the lists From and To of New connection instead of in the model
