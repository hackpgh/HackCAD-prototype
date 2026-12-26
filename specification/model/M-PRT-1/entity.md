---
id: M-PRT-1
title: Printer profile and plate
status: active
version: 0.21.1
rev: 1
page: ARCH.2
slot: entities
order: 14
level: entity
realizes: [F-PRT-1, F-PRT-3, F-XCH-2]
hash: a363e1707bfd
refs: [M-BODY-1]
---

F1: id: string · key — for example prusa-mk4
F2: name: string — for example Bambu P1S + AMS
F3: buildVolume: Size — width, depth and height in mm
F4: slots: int — filaments that can be loaded at once
F5: nozzle: decimal — diameter in mm
F6: clearances: map — press, slip, run, hinge and clear gaps in mm, each with its origin (default, edited or test fit) and date
F7: overhangLimit: decimal — steepest angle printed without support
F8: slicer: enum · optional — prusaslicer or bambustudio, which sets how 3MF slots are written
F9: packing: Packing · optional — kept in the project with its print settings: the plates, each with material, colour, edge distance and placed bodies, the bodies left off, and a fingerprint of what was packed
F10: sources: map — where each value of the profile comes from
F11: owner: enum — built-in, space or the member's own
R1: bodies: → M-BODY-1 (0..*) — what is placed on the plates
I1: A body on a plate MUST fit inside the build volume
I2: Clearance values MUST be changed in the profile, not in a document
