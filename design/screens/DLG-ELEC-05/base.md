---
id: DLG-ELEC-05
title: Export config
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-27#p24, SRC-15#p24]
serves: [F-ELEC-6]
satisfies: [F-ELEC-6.AC7, F-ELEC-6.AC8]
maturity: draft
hash: 6a87ec82caf1
pins: [definition@0.2.0]
---

E1: Firmware | "FluidNC", "Marlin", "Custom script" | remembered for the project
E2: Axes | one row per driven joint | steps per mm or per degree, travel limits and pins, each with where it comes from ("belt 20T, 1/16 steps")
E3: Script template | a `.txt` or `.tmpl` file | shown for Custom script
E4: Preview | the file as it will be written | scrolls; values from the model are highlighted
E5: Save | — | `config.yaml`, `Configuration.h` or the template's name
S1: state missing value: → the row reads "No motor on the pan axis" and Save is disabled
S2: state unknown name in the template: → "Line 12: {pan_speed} is not a value HackCAD knows." with the list of names
I1: entry: Export config in the Assembly tab or the Electronics tools
I2: exit: the file is saved, and the hint bar shows its name with Show in folder
A1: the preview is a read-only text area that a screen reader can read line by line
<!-- file: prose.md -->
This dialog writes the machine's own numbers as settings for its firmware.
