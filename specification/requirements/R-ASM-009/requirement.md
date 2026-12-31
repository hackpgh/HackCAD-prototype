---
id: R-ASM-009
title: Interference and tightest gap
status: active
version: pending
rev: 1
page: REQ.ASM
slot: reqs
order: 9
source: [F-ASM-3.AC1, F-ASM-3.AC2, F-ASM-3.C2]
constrained_by: [A-ASM-1, A-KERN-1]
design: [SCR-ASM-02.E3, SCR-ASM-02.E4, SCR-ASM-02.E5, SCR-ASM-02.E6, SCR-ASM-02.E7, SCR-ASM-02.S2, SCR-ASM-02.S3, SCR-ASM-02.S4]
requires: [R-ASM-005]
hash: db7e8bccb7f1
pins: [specification@0.21.4]
refs: [A-ASM-1]
---

C1: A-ASM-1 MUST report each pair of bodies whose shared volume is more than 0.001 mm3, with both names and the volume.
C2: A-ASM-1 MUST NOT report parts that only touch.
C3: A-ASM-1 MUST list an overlap that is meant apart, with what it is: a fit stored on a feature, as long as the overlap is no deeper than that fit, a screw in the thread of its hole, an insert or a pressed library part in its hole, and the screw of a pocket-hole joint.
C4: A-ASM-1 MUST report the smallest distance between bodies that do not touch, with both names.
C5: A-ASM-1 MUST include reference bodies, such as travel envelopes, unless the member turns them off.
C6: A-ASM-1 MUST be able to check the positions as shown, with all sliding joints at their highest limit, and with all at their lowest.
C7: A-ASM-1 MUST mark the result out of date when a part, a joint value or a fit changes.
C8: A-ASM-1 MUST report a body that could not be checked instead of leaving it out.
C9: A-ASM-1 MUST let the member stop a check and go on working while it runs, and check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.
V1: The handheld gives 9 bodies, 0 overlaps and a tightest gap of 0.2 mm.
