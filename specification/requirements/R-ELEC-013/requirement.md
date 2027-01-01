---
id: R-ELEC-013
title: Controller template and the KiCad suggestion
status: active
version: pending
rev: 2
page: REQ.ELEC
slot: reqs
order: 13
source: [F-ELEC-2.C5, F-ELEC-2.AC12, SRC-15#p28, SRC-19#p10, SRC-19#p27]
requires: [R-ELEC-012]
constrained_by: [A-LIB-1, A-ELEC-1, A-UI-1]
design: [SCR-ELEC-02.E20]
hash: 73690beebd87
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-LIB-1, A-UI-1]
---

C1: A-LIB-1 MUST ship a controller board template with a D-pad, ABXY, Start, Select, an analog stick with its ADC, and a Raspberry Pi Zero 2 W, with every control mapped to a pin.
C2: A-LIB-1 MUST ship that template fully routed on two copper layers, with 0 design errors and 0 unrouted connections at 0.6 mm width and 0.4 mm clearance.
C3: A-ELEC-1 MUST insert the template as an independent board that can be edited, with new IDs and without name clashes in the project's netlist; its GND joins the project's net of that name.
C4: A-UI-1 MUST suggest KiCad once per board when the netlist connections on the board go over 50, with Link a KiCad file and Not now, without stopping the member's work. Link a KiCad file opens Add board with the card for KiCad chosen.
V1: The template opens with 0 errors and 0 unrouted; the 51st connection brings up the suggestion once.
