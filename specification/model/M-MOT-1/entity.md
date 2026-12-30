---
id: M-MOT-1
title: Motion link and study
status: active
version: pending
rev: 1
page: ARCH.2
slot: entities
order: 11
level: entity
realizes: [F-MOT-1, F-MOT-2, F-MOT-3]
hash: c0549d76ad11
refs: [M-ASM-2]
---

F1: id: string · key — for example link-2, drive-1 or study-1
F2: kind: enum — link, drive or study, kept in a list of its own for each
F3: linkType: enum · optional — gears, belt, screw or rack
F4: sizes: map · optional — teeth, driven teeth, pitch, lead and module as numbers, from which the ratio is worked out; each is read from the parts until it is typed
F5: speed: number · optional — of a drive, in rpm or mm/s; read from the motor part until it is typed
F6: study.range: string · optional — one cycle, full travel of each joint, or from and to values
F7: study.plots: list<string> · optional — joint values to record
F8: study.envelopes: list<string> · optional — reference instances, such as a camera, that count as obstacles
F9: reverse: boolean · optional — of a link: the other direction than the parts themselves would turn
F10: offsets: list<number> · optional — of a link: how far apart the two movements were when the link took hold, one for each driver
F11: motor: map · optional — of a link, for the firmware numbers: steps per turn, 200 by default, and microsteps, 16 by default
R1: driver: → M-ASM-2 (1..*) — the joints that lead; more than one only for lead screws that go together
R2: driven: → M-ASM-2 (0..1) — the joint that follows; none for a drive
I1: Links MUST NOT form a loop with disagreeing ratios
I2: A ratio MUST NOT be zero
