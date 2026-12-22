---
id: F-ELEC-9
title: Modules and measured boards on a mounting plate
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 9
source: [SRC-15#p18, SRC-15#p50, SRC-18#p30, SRC-22#p18, SRC-23#p13, SRC-24#p20, SRC-27#p19, SRC-29#p4]
requires: [F-LIB-1, F-LIB-2, F-FEAT-1, F-FEAT-5, F-FAB-1]
hash: f452e238372f
pins: [definition@0.11.2]
---

G1: A member using ready-made modules instead of a custom board wants them held in the right place without measuring their holes.
C1: Must: common modules are library parts with their real outline, mounting holes, ports and pins (LB-1).
C2: A module can be inserted together with the standoffs that hold it.
C3: A printed mounting plate carries several modules on standoffs under their own holes.
C4: A board that is not in the library can be described by its outline, holes and ports.
AC1: Four modules placed on a plate, each with four holes, give 16 standoffs, each centred under a hole, for heat-set inserts (UC-1) (SRC-27#p19, step 18).
AC2: Modules that would come closer than 2 mm are pushed apart to 2 mm (UC-1) (SRC-27#p19, step 18).
AC3: An ESP32-C3 SuperMini inserted with its standoffs sits on the floor of the body, its standoffs are part of that body, and the check reports the smallest clearance around it and whether its USB port lines up with an opening (UC-2) (SRC-24#p20, step 19).
AC4: A board typed as 100 × 70 mm with four holes 92 × 62 mm apart and two ports can be enclosed like a library board (UC-3) (SRC-23#p13, step 12).
AC5: In an inch project those millimetre sizes are accepted and kept as typed (UC-3) (SRC-23#p13, step 12).
