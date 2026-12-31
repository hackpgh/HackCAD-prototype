---
id: R-ELEC-032
title: Pin map, presets and the automatic ADC
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 32
source: [F-ELEC-6.C2, F-ELEC-6.AC1, F-ELEC-6.AC3, F-ELEC-6.AC4, SRC-15#p24, SRC-19#p9, SRC-27#p20]
requires: [R-ELEC-031]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-06.E2, SCR-ELEC-06.S2, SCR-ELEC-07.E1, SCR-ELEC-07.E2, SCR-ELEC-07.E3, SCR-ELEC-07.E4, SCR-ELEC-07.S1, SCR-ELEC-07.S2, SCR-ELEC-07.S3, SCR-ELEC-07.S4, SCR-ELEC-07.I1, SCR-ELEC-07.I2, SCR-ELEC-07.I3, SCR-ELEC-07.A1]
hash: 3322babd75b5
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST show for each pin of the chosen controller what it can do (digital in, digital out, analog in, I²C, PWM, input only), taken from the library part, and what it is connected to.
C2: A-ELEC-1 MUST refuse an assignment to a pin that is in use or cannot do what the part needs, with the reason and the pins that fit.
C3: A-LIB-1 MUST ship the presets "2-axis stepper controller" and "Emulator controls" as data files that name the parts they need and the pins they use.
C4: A-ELEC-1 MUST apply a preset as one command that connects signals, power and ground of every part it names, and leaves connections of other parts alone.
C5: A-ELEC-1 MUST list the parts that a preset needs and the project lacks, and change nothing until they are there.
C6: A-ELEC-1 MUST add an ADC module when an analog part is connected to a controller without a free analog input, connect it to the controller over I²C and to power and ground, and connect the part to it, as part of the same command.
C7: A-UI-1 MUST say in a note what was added, with Undo, and show the number of connections still to route.
V1: The 2-axis preset connects an ESP32, two drivers and two motors in one step; placing a stick on a Raspberry Pi adds an ADC over I²C.
<!-- file: TC-1.md -->
---
id: TC-1
title: Two presets
verifies: [C3, C4, C5]
---

GoogleTest.
Given an ESP32 DevKit, two TMC2209 drivers and two NEMA motors, when the 2-axis preset is applied, then each driver has step, direction, enable, power and ground connected, each motor has 4 connections to its own driver, and one undo removes them all; a relay that was wired before is unchanged.
Given only one driver, then the result names one missing stepper driver and nothing has changed.
<!-- file: TC-2.md -->
---
id: TC-2
title: Pins that fit
verifies: [C1, C2]
---

GoogleTest.
Given an ESP32 DevKit, when an LED is assigned to GPIO 34, then it is refused as input only, and the pins offered do not include 34, 35, 36 and 39.
When a second part is assigned to GPIO 4 that is in use, then it is refused with the first part's name.
<!-- file: TC-3.md -->
---
id: TC-3
title: Emulator controls and the ADC (S6 step 6)
verifies: [C6, C7]
---

Qt Test.
Given a board with a Raspberry Pi Zero 2 W, D-pad, ABXY, Start, Select and stick, when Pin map ▸ Preset ▸ Emulator controls is chosen, then all 10 switches have a pin, an ADC module is in the tree connected over I²C, the stick's two axes go to it, the note says so, and the status bar shows the number of connections to route.
When one button's pin is changed to a free one, then the change is kept and the count is the same.
<!-- file: prose.md -->
**Requirement.** The pin map lists the controller's pins, what each can do (digital, analog, I²C, PWM, input only) and what it is connected to. A pin that is taken or cannot do the job is refused with the reason, and the pins that fit are offered.

Presets fill the map in one step:

- **2-axis stepper controller** connects an ESP32, two stepper drivers and two motors, with power and ground.
- **Emulator controls** connects a D-pad, ABXY, Start, Select and an analog stick to a Raspberry Pi.

Every pin can be changed afterwards. If a part that the preset needs is missing, it is named and nothing is changed.

A Raspberry Pi has no analog inputs. When an analog part such as a stick is connected to a controller without a free one, HackCAD adds a small ADC module, connects it over I²C, and says so in a note with Undo. The panel counts the connections still to route.

**Rationale.** Pin maps assume knowledge of GPIO, ADC and I²C that most members do not have (UF-18, SRC-19#p27).

**Verification.** Core tests apply both presets and check every pin's ability. A shell test does step 6 of the handheld.
