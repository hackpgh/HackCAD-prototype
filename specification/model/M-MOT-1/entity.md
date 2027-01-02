---
id: M-MOT-1
title: Motion link and study
status: active
version: pending
rev: 2
page: ARCH.2
slot: entities
order: 11
level: entity
realizes: [F-MOT-1, F-MOT-2, F-MOT-3]
hash: 156fa8af6c9b
refs: [M-ASM-2]
---

F1: id: string · key — for example link-2, drive-1 or study-1
F2: kind: enum — link, drive or study, kept in a list of its own for each
F3: linkType: enum · optional — gears, belt, screw or rack
F4: sizes: map · optional — teeth, driven teeth, pitch, lead and module as numbers, from which the ratio is worked out; each is read from the parts until it is typed
F5: speed: number · optional — of a drive, in rpm or mm/s; read from the motor part until it is typed
F6: study.kind: enum · of a study — turn for one turn of a motor, travel for every joint to its limits, press for every switch with a button, or custom for values over time
F7: study.plots: list<map> · optional — the joints with their free movement that are shown as curves, at most 6; none for the one that HackCAD picks
F8: study.references: boolean · of a study — whether reference bodies, such as a camera, count as obstacles; true unless turned off
F9: reverse: boolean · optional — of a link: the other direction than the parts themselves would turn
F10: offsets: list<number> · optional — of a link: how far apart the two movements were when the link took hold, one for each driver
F11: motor: map · optional — of a link, for the firmware numbers: steps per turn, 200 by default, and microsteps, 16 by default
F12: study.collisions: boolean · of a study — whether it looks for parts that hit each other; true unless turned off
F13: study.mate: string · optional — of one turn: the joint whose motor turns
F14: study.rows: list<map> · optional — of a custom study: for each joint its values in mm or degrees at times in seconds; between two of them it moves evenly
R1: driver: → M-ASM-2 (1..*) — of a link or a drive: the joints that lead; more than one only for lead screws that go together
R2: driven: → M-ASM-2 (0..1) — the joint that follows; none for a drive
I1: Links MUST NOT form a loop with disagreeing ratios
I2: A ratio MUST NOT be zero
