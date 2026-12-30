---
id: R-MOT-001
title: Links between joints
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 1
source: [F-MOT-1.C1, F-MOT-1.AC6, F-MOT-1.C8]
constrained_by: [A-MOT-1, A-ASM-1]
design: [SCR-MOTION-02.E1, SCR-MOTION-02.E2, SCR-MOTION-02.E3, SCR-MOTION-02.E5, SCR-MOTION-02.S2, SCR-MOTION-02.S3]
requires: [R-ASM-005]
hash: f24b8fde9ee9
pins: [specification@0.21.4]
refs: [A-MOT-1]
---

C1: A-MOT-1 MUST offer these links: gear pair (revolute to revolute), belt (revolute to slider, or revolute to revolute), lead screw (revolute to slider or cylindrical) and rack and pinion (revolute to slider).
C2: A-MOT-1 MUST keep the linked movements at their ratio within 0.001 mm or 0.001 degrees in both directions, whichever side is moved.
C3: A-MOT-1 MUST work out the ratio from teeth for gears, teeth x pitch for belts, pitch x starts for screws, and pi x module x teeth for racks, with the sizes that the parts state until the member types others.
C4: A-MOT-1 MUST stop all linked movements when any of them reaches its limit.
C5: A-MOT-1 MUST refuse a link that would drive a joint that another link already drives, or that would close a loop with a different ratio, naming the other link.
C6: A-MOT-1 MUST let several lead screws be driven together as one movement.
C7: A-MOT-1 MUST let a link's direction be reversed.
C8: A-MOT-1 MUST work out steps per mm and steps per degree from the motor's steps per turn (200 by default), the microstepping (1/16 by default) and the ratio, shown to 2 decimals.
C9: A-MOT-1 MUST keep a link that has lost one of its joints, marked as incomplete, without moving anything by it.
C10: A-MOT-1 MUST count the turns of a joint on past a full turn, so that a linked part does not jump at 360 degrees.
C11: A-MOT-1 MUST leave the parts where they are when the sizes or the direction of a link change.
C12: A-MOT-1 MUST remove a link of which no joint is left.
V1: Turning either screw moves the gantry 8 mm per turn and stops at the slider's limit.
