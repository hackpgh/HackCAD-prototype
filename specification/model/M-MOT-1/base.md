---
id: M-MOT-1
title: Motion link and study
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 11
level: entity
realizes: [F-MOT-1, F-MOT-2, F-MOT-3]
hash: 5bbd038aa4aa
---

F1: id: string · key — for example link-2 or study-1
F2: kind: enum — link, drive or study
F3: linkType: enum · optional — gear, belt, leadscrew, rack or linkage
F4: ratio: string · optional — driven movement per unit of driver movement, as an expression
F5: drive: map · optional — motor, speed and steps per turn
F6: study.range: string · optional — one cycle, full travel of each joint, or from and to values
F7: study.plots: list<string> · optional — joint values to record
F8: study.envelopes: list<string> · optional — reference instances, such as a camera, that count as obstacles
R1: driver: → M-ASM-2 (1) — the joint that leads
R2: driven: → M-ASM-2 (0..*) — the joints that follow
I1: Links MUST NOT form a loop with disagreeing ratios
I2: A ratio MUST NOT be zero
<!-- file: prose.md -->
Motion added on top of joints. A link makes one joint follow another by a ratio, as gears and belts do; a drive turns a joint; a study says which joint to run, over what range and what to plot (SRC-15#p17, SRC-15#p22). Plots and collisions are results and are not saved.
