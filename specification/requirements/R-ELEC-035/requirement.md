---
id: R-ELEC-035
title: E-stop safety rule and the electronics design check
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 35
source: [F-ELEC-7.C1, F-ELEC-7.AC1, SRC-15#p22, SRC-23#p12]
requires: [R-ELEC-023, R-ELEC-031]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-09.E1, SCR-ELEC-09.E2, SCR-ELEC-09.S1, SCR-ELEC-09.S2, SCR-ELEC-09.S4, SCR-ELEC-09.I1, SCR-ELEC-09.I2, SCR-ELEC-09.A1, SCR-ELEC-09.E7]
hash: ebd68c0b1706
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-LIB-1, A-UI-1]
---

C1: A-LIB-1 MUST mark emergency-stop parts with the rule `breaks_motor_power` and give relays and power parts the pin roles that the rule needs (supply in, switched out, coil).
C2: A-ELEC-1 MUST pass the rule when every path in the netlist from a motor supply to a motor or its driver goes through the E-stop's contact, or through a relay's switched contact whose coil current goes through the E-stop's contact.
C3: A-ELEC-1 MUST report an error when the E-stop is connected only to controller pins, or when the relay's coil is driven by a controller pin without passing the E-stop.
C4: A-ELEC-1 MUST report an error when at least one motor supply bypasses the E-stop, naming that motor.
C5: A-ELEC-1 MUST report a warning when an E-stop is in the project and not connected.
C6: A-UI-1 MUST run all electronics checks from Design check, list each finding with its level and one sentence, and mark the list as out of date after a change to the project.
C7: A-ELEC-1 MUST report as not checked each motor whose supply the netlist does not name, and each motor with a supply in a project without an E-stop.
C8: A-UI-1 MUST say in the result of Design check that it does not certify a machine, and name what it did not look at.
V1: The mill's E-stop through the relay passes; the same E-stop wired only to GPIO 4 is an error.
