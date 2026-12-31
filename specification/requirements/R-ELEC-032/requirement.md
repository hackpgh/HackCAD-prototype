---
id: R-ELEC-032
title: Pin map, presets and the automatic ADC
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 32
source: [F-ELEC-6.C2, F-ELEC-6.AC1, F-ELEC-6.AC3, F-ELEC-6.AC4, SRC-15#p24, SRC-19#p9, SRC-27#p20]
requires: [R-ELEC-031]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-06.E2, SCR-ELEC-06.S2, SCR-ELEC-07.E1, SCR-ELEC-07.E2, SCR-ELEC-07.E3, SCR-ELEC-07.E4, SCR-ELEC-07.S1, SCR-ELEC-07.S2, SCR-ELEC-07.S3, SCR-ELEC-07.S4, SCR-ELEC-07.I1, SCR-ELEC-07.I2, SCR-ELEC-07.I3, SCR-ELEC-07.A1]
hash: 9ebe76da0f14
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-LIB-1, A-UI-1, R-ELEC-031]
---

C1: A-ELEC-1 MUST show for each pin of the chosen controller what it can do (digital in, digital out, analog in, I²C data, I²C clock, PWM, input only), what to mind about it, both taken from the library part with the maker's paper as its source, and what it is connected to.
C2: A-ELEC-1 MUST refuse an assignment to a pin that is in use or cannot do what the part needs, with the reason and the pins that fit; a wire that is drawn between two pins (R-ELEC-031 C2) may join a pin in use, but not one that cannot do what is needed or must stay free.
C3: A-LIB-1 MUST ship the presets "2-axis stepper controller" and "Emulator controls" as data files that name the parts they need and the pins they use.
C4: A-ELEC-1 MUST apply a preset as one command that connects signals, power and ground of every part it names, and leaves connections of other parts alone.
C5: A-ELEC-1 MUST list the parts that a preset needs and the project lacks, and change nothing until they are there.
C6: A-ELEC-1 MUST add an ADC module when an analog part is connected to a controller without a free analog input, connect it to the controller over I²C and to power and ground, and connect the part to it, as part of the same command.
C7: A-UI-1 MUST say in a note what was added, with Undo, and show the number of connections still to route.
V1: The 2-axis preset connects an ESP32, two drivers and two motors in one step; placing a stick on a Raspberry Pi adds an ADC over I²C.
