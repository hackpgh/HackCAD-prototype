---
id: SCR-ELEC-07
title: Pin map
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p9, SRC-24#p21, SRC-18#p37, SRC-15#p24]
serves: [F-ELEC-6]
satisfies: [F-ELEC-6.AC3, F-ELEC-6.AC4, F-ELEC-6.AC6]
maturity: draft
hash: d9b32532b784
pins: [definition@0.2.0]
---

E1: Pin table | the controller's pins | pin, what it can do ("digital", "analog", "I²C"), what it is wired to, and its name in code
E2: Preset | "2-axis stepper controller", "Emulator controls" | fills the table; every pin can still be changed
E3: Converter note | added analog parts | "An ADC was added for the stick and connected over I²C." with Undo
E4: To route | connections not yet made | "22 to route"; the same count as the status bar
E5: Export as Arduino header | — | saves `<project>_pins.h`
E6: Name in code | made from the part's name | can be edited; capital letters, digits and _
S1: state no controller: → "Place a controller first, for example an ESP32 DevKit."
S2: state pin used twice: → both rows are red with "GPIO 8 is already used by LED DIN."
S3: state pin cannot do it: → "GPIO 34 is input only. The LED needs an output." and the pin is not assigned
S4: state no free pin: → "No free analog pin. Add an ADC." with Add
S5: state names clash: two names in code are equal → both are red, and export is disabled
I1: entry: Pin map in the Electronics tools
I2: pick a pin from a list of pins that fit, or click it on the board
I3: exit: changes go to the netlist at once
A1: the table can be used entirely with the keyboard, with arrow keys and Enter
<!-- file: prose.md -->
The pin map says which controller pin each part uses. Presets fill it for common set-ups, so nobody has to know GPIO, ADC or I²C to get started.
