---
id: F-ELEC-6
title: Wiring list, pin map and machine config export
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 6
source: [SRC-15#p22, SRC-15#p24, SRC-15#p29, SRC-18#p37, SRC-18#p38, SRC-19#p9, SRC-22#p18, SRC-23#p12, SRC-24#p21, SRC-27#p20, SRC-27#p24]
requires: [F-ELEC-3, F-ASM-2, F-ASM-3, F-MOT-1]
hash: 0604fbb5469f
pins: [definition@0.11.2]
---

G1: A member wiring modules wants one record of what connects to what, so the bench, the parts list and the firmware all agree.
C1: Should: each connection between modules is listed with its wire length, and the parts list adds spare (TU-8).
C2: Must: ready-made pin maps exist for common setups, and an analog part placed on a board without analog inputs brings its converter with it (UF-18).
C3: Should: a list of connections can be pasted instead of clicked, and wires show in the model as thin lines (UF-76).
C4: Should: pin numbers can be exported for Arduino code (TU-8).
C5: Should: a machine's settings can be exported for the firmware the member chooses, with the numbers taken from the model (UF-20).
AC1: Choosing the 2-axis stepper controller setup wires both motors, both drivers and the controller in one step (UC-1) (SRC-27#p20, step 19).
AC2: Each connection has a length measured along its route, and the parts list shows that length plus 10% (UC-1) (SRC-27#p20, step 19).
AC3: Placing an analog stick on the handheld's board adds a converter module connected over I²C (UC-2) (SRC-19#p9, step 6).
AC4: After the emulator controls setup is chosen, every control has a pin, any pin can be changed, and the connections still to route are counted (UC-2) (SRC-19#p9, step 6).
AC5: A pasted list of connections is added to the netlist, and each line that cannot be understood is listed with its reason (UC-1) (SRC-24#p21, step 20).
AC6: The exported header for the toaster defines LED_PIN as 8, MOTOR_IN1 as 4 and MOTOR_IN2 as 5 (UC-3) (SRC-24#p21, step 20).
AC7: The exported FluidNC settings for the camera slider hold its steps per mm, steps per degree, travel limits and pins, equal to the model's values (UC-3) (SRC-27#p24, step 23).
AC8: Changing the slider's travel and exporting again gives the new limit (UC-3).
