---
id: R-ELEC-023
title: Electronics modules and their standoffs
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 23
source: [F-ELEC-9.C1, F-ELEC-9.C2, F-ELEC-9.AC3, SRC-15#p50, SRC-24#p20, SRC-27#p19, SRC-22#p18]
requires: [R-ELEC-011]
constrained_by: [A-LIB-1, A-EVAL-1, A-ELEC-1, A-UI-1]
design: [DLG-ELEC-06.E6, DLG-ELEC-06.S2, SCR-ELEC-09.E5]
hash: 7aad7c36d6e4
pins: [specification@0.19.16]
---

C1: A-LIB-1 MUST ship on the Electronics shelf at least: ESP32 DevKit, ESP32-C3 SuperMini, TMC2209 driver, stepper driver (external), buck converter, relay module with 1 channel, DRV8833 motor driver, FluidNC controller with 4 axes, and WS2812B strip with 8 LEDs.
C2: A-LIB-1 MUST give each module its outline, mounting holes, ports with position and size, pins with names and roles, height, whether it runs warm, and the source of its dimensions.
C3: A-EVAL-1 MUST insert a module as Part + standoffs on a flat face of a body by adding one standoff under each mounting hole to that body, at a default height of 5 mm, with the module on top of them.
C4: A-EVAL-1 MUST use four corner supports for a module without mounting holes, each reaching 2 mm under the board's corner.
C5: A-EVAL-1 MUST move the standoffs with the module and remove them when the module is deleted.
C6: A-ELEC-1 MUST report for a module inside a body the smallest distance to that body and to other parts, not counting its own standoffs, and for each port whether an opening lies in front of it within 1 mm of its centre.
C7: A-UI-1 MUST list these findings in the Design check panel when Design check is clicked.
V1: An ESP32-C3 SuperMini dropped on a floor as Part + standoffs adds its supports to that body, and the check reports its clearance and its USB port.
