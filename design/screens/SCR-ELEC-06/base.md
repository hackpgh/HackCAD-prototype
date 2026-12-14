---
id: SCR-ELEC-06
title: Wiring list
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p9, SRC-22#p18, SRC-23#p12, SRC-24#p21, SRC-27#p20, SRC-18#p38]
serves: [F-ELEC-6, F-ELEC-7 (E6 S4)]
satisfies: [F-ELEC-6.AC1, F-ELEC-6.AC2, F-ELEC-6.AC5]
maturity: draft
hash: 7961a2d02ba5
pins: [definition@0.2.0]
---

E1: Connection rows | the netlist's connections between modules | from, to, net, length and "with spare"
E2: Preset | "2-axis stepper controller", "Emulator controls" | wires the parts it recognises in one step
E3: Paste pin list | the clipboard, or a text box | shows what will be added before it is added
E4: Wires in the model | — | thin lines in the net's colour; can be hidden
E5: Total | all rows | "7 connections · 2.9 m with spare"
E6: Cable path | the moving cable's row | "Free cable", "Cable chain"; asked for when one end moves
E7: Length field | the routed length | typing a value replaces it and marks it "typed"
S1: state empty: → "Click a pin, then where it goes. Or choose a preset."
S2: state preset incomplete: a part the preset needs is missing → "This preset needs 2 stepper drivers. The project has 1." with Add from library
S3: state paste problems: → good lines are ticked, bad ones are listed with a reason: "Line 3: no part called ESP23. Did you mean ESP32?"
S4: state end moves: → "The pan motor moves. How does its cable travel?" with the two choices of E6
I1: entry: Wiring in the Electronics tools
I2: click a pin on a module, then another pin; the row is added
I3: a row can be deleted; hovering a row highlights its wire
I4: exit: the rows appear in the BOM with 10% spare
A1: pins can be picked from a list by name instead of in the model
<!-- file: prose.md -->
The wiring list is the record of what connects to what between ready-made modules, with a length for every wire.
