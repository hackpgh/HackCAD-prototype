---
id: R-LIB-017
title: Electronics modules with real holes and ports
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 17
requires: [R-LIB-006]
source: [F-LIB-1.AC6, F-LIB-1.C1]
constrained_by: [A-LIB-1, M-LIB-1]
hash: 1839035b15c5
pins: [specification@0.20.18]
---

C1: A-LIB-1 MUST ship modules for the ESP32 DevKit, TMC2209 and A4988 stepper drivers, an LM2596 buck converter, a one-channel relay and an L298N motor driver.
C2: Each module MUST have its outline, board thickness, tallest part, mounting holes, the place and size of each port, and keep-out zones, and name the board version and source it was measured from.
C3: Each module MUST have connectors for its bottom face, its mounting holes and its ports, and a footprint of standoffs or, without mounting holes, of a holder for its edges.
C4: A-LIB-1 MUST state in the details that boards with the same name differ between makers.
V1: Each module is compared with a table of measured values.
