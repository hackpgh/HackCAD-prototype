---
id: M-PRT-1
title: Printer profile and plate
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 14
level: entity
realizes: [F-PRT-1, F-PRT-3, F-XCH-2]
hash: 04ebdb41f94c
---

F1: id: string · key — for example prusa-mk4
F2: name: string — for example Bambu P1S + AMS
F3: buildVolume: Size — width, depth and height in mm
F4: slots: int — filaments that can be loaded at once
F5: nozzle: decimal — diameter in mm
F6: clearances: map — slip, running and press values used by fits, editable per printer
F7: overhangLimit: decimal — steepest angle printed without support
F8: slicer: enum — prusaslicer or bambustudio, which sets how 3MF slots are written
F9: plates: list<Plate> · optional — in the project: bodies with quantity, orientation and position
R1: bodies: → M-BODY-1 (0..*) — what is placed on the plates
I1: A body on a plate MUST fit inside the build volume
I2: Clearance values MUST be changed in the profile, not in a document
<!-- file: prose.md -->
A printer the member uses, and the plates arranged for it. The profile part is shared data that fills the `printer.*` values; the plates belong to the project (SRC-15#p19, SRC-15#p50).
