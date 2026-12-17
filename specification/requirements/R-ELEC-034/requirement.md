---
id: R-ELEC-034
title: Machine config export
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 34
source: [F-ELEC-6.C5, F-ELEC-6.AC7, F-ELEC-6.AC8, SRC-15#p24, SRC-27#p24]
requires: [R-ELEC-032]
constrained_by: [A-XCH-1, A-MOT-1, A-ELEC-1, A-UI-1]
design: [DLG-ELEC-05.E1, DLG-ELEC-05.E2, DLG-ELEC-05.E3, DLG-ELEC-05.E4, DLG-ELEC-05.E5, DLG-ELEC-05.S1, DLG-ELEC-05.S2, DLG-ELEC-05.I1, DLG-ELEC-05.I2, DLG-ELEC-05.A1]
hash: c298acccac4d
pins: [specification@0.10.15]
---

C1: A-XCH-1 MUST collect for each driven joint its steps per mm or per degree from A-MOT-1 (motor steps, microstepping and drive ratio), its travel limits, and its step, direction, enable and limit-switch pins from the netlist.
C2: A-XCH-1 MUST write these values as a FluidNC `config.yaml`, as the matching lines of a Marlin `Configuration.h`, or through a custom template.
C3: A-XCH-1 MUST replace names in braces in a custom template, such as `{x_steps_per_mm}`, with the model's values, write `{{` as a plain brace, and refuse a template with an unknown name, giving its line.
C4: A-XCH-1 MUST write numbers with a decimal point and at most three decimals on every system.
C5: A-XCH-1 MUST refuse the export when an axis lacks a motor, limits or a step or direction pin, naming the axis and what is missing.
C6: A-XCH-1 MUST start every file with a comment that names the project, the date and that the values come from HackCAD.
C7: A-UI-1 MUST show the file before it is saved and remember the firmware for the project.
V1: The slider's FluidNC file has 80 steps per mm and 0 to 500 mm for the slide, and 26.667 steps per degree and −45° to 45° for the pan.
