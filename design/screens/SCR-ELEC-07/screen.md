---
id: SCR-ELEC-07
title: Pin map
status: active
version: pending
rev: 4
area: ELEC
source: [SRC-19#p9, SRC-24#p21, SRC-18#p37, SRC-15#p24]
serves: [F-ELEC-6]
satisfies: [F-ELEC-6.AC3, F-ELEC-6.AC4, F-ELEC-6.AC6]
maturity: draft
hash: 1980cde911bb
pins: [definition@0.12.4]
---

E1: Pin table | the controller's pins | pin, what it can do ("digital", "analog", "I²C data"), what it is wired to, and its name in code
E2: Preset | "2-axis stepper controller", "Emulator controls" | fills the table in one step as soon as it is chosen; every pin can still be changed
E3: Converter note | added analog parts | "An ADC was added for the stick and connected over I²C." with Undo
E4: To route | connections not yet made | "22 to route"; the same count as the status bar
E5: Export as Arduino header | — | saves `<project>_pins.h`
E6: Name in code | made from the part's name | can be edited; capital letters, digits and _
S1: state no controller: → "Place a controller first, for example an ESP32 DevKit."
S2: state pin in use: → the lists offer only pins that are free, so a pin is not given twice here; an assignment that names it all the same is refused with "GPIO 8 is already used by LS1 DIN (LED strip)." and the free pins that fit; a wire drawn in Wiring may join a pin in use, and the row then shows the first part "and 1 more"
S3: state pin cannot do it: → "GPIO 34 is input only. D1 (LED, red, 5 mm) needs an output." and the pin is not assigned; the lists offer pins that fit only, so this is said in Wiring and for a pasted line
S4: state no free pin: → "No free analog pin · add an ADC" with Add
S5: state names clash: two names in code are equal → both are red, and export is disabled
I1: entry: Pin map in the Electronics tools
I2: pick a pin from a list of pins that fit, from both sides: Wired to for the chosen pin of the controller, Goes to for the chosen pin of a part
I3: exit: changes go to the netlist at once
A1: the table can be used entirely with the keyboard, with arrow keys and Enter
