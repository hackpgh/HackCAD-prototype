---
id: R-CAM-038
title: Mill this board
status: active
version: pending
rev: 3
page: REQ.CAM
slot: reqs
order: 38
source: [F-CAM-8.C5, F-CAM-8.AC2, F-CAM-8.AC4]
constrained_by: [A-CAM-1, A-ELEC-1, A-CAM-3]
design: [SCR-CAM-05.I1, SCR-CAM-05.E1, SCR-CAM-05.S2, SCR-CAM-05.S3]
requires: [R-CAM-036, R-CAM-026]
hash: f5f612d2f183
refs: [A-CAM-1, A-CAM-3]
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST make a complete job from a board with one action: the space's board-milling machine, copper-clad stock of the board's thickness with a margin of at least 12.35 mm if pins are needed, the zero, and the operations of the board sequence.
C2: A-CAM-1 MUST choose the machine that the space library marks for circuit boards.
C3: A-CAM-1 MUST ask when there is none or more than one.
C4: A-CAM-1 MUST make the affected operations again when traces, holes, the outline or the board's rules change, keeping the member's changes to bits, feeds, passes and tabs.
C5: A-CAM-1 MUST mark the simulation out of date after every change to the board's geometry.
C6: A-CAM-1 MUST keep a job for viewing after its board was deleted.
C7: A-CAM-1 MUST refuse to post such a job.
C8: A-CAM-3 MUST write the board's job as one file per side with the bit changes inside it for a profile in the mode "one file per setup".
C9: A-CAM-3 MUST refuse a board's job while its machine profile is not Ready.
C10: A-CAM-1 MUST make the registration pins anew when the job is made again and a pin stands in or too near the board or its copper, or in the way of the outline bit.
C11: A-CAM-1 MUST refuse to make the job again when no good place for the pins exists, and say why.
C12: A-CAM-1 MUST make a typed depth that went through the board before go through it after the board changed its thickness.
C13: A-CAM-1 MUST tell the member what it changed by itself when the job was made again, in the job and before the files are written: new places of pins with the warning not to use pin holes that were drilled before, depths and tabs.
C14: A-CAM-3 MUST refuse a board's job in which the hole of a pin goes through the board or its copper.
V1: The handheld's double-sided board goes from one click to two clean setups.
