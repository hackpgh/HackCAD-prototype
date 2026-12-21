---
id: R-ASM-009
title: Interference and tightest gap
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 9
source: [F-ASM-3.AC1, F-ASM-3.AC2, F-ASM-3.C2]
constrained_by: [A-ASM-1, A-KERN-1]
design: [SCR-ASM-02.E3, SCR-ASM-02.E4, SCR-ASM-02.E5, SCR-ASM-02.E6, SCR-ASM-02.E7, SCR-ASM-02.S2, SCR-ASM-02.S3, SCR-ASM-02.S4]
requires: [R-ASM-005]
hash: f4fb5b1f274c
pins: [specification@0.20.9]
---

C1: A-ASM-1 MUST report each pair of bodies whose shared volume is more than 0.001 mm3, with both names and the volume.
C2: A-ASM-1 MUST NOT report parts that only touch.
C3: A-ASM-1 MUST list an overlap that comes from a fit stored on a feature apart as intended, as long as it is no deeper than that fit.
C4: A-ASM-1 MUST report the smallest distance between bodies that do not touch, with both names.
C5: A-ASM-1 MUST include reference bodies, such as travel envelopes, unless the member turns them off.
C6: A-ASM-1 MUST be able to check the positions as shown, with all sliding joints at their highest limit, and with all at their lowest.
C7: A-ASM-1 MUST mark the result out of date when a part, a joint value or a fit changes.
C8: A-ASM-1 MUST report a body that could not be checked instead of leaving it out.
C9: A-ASM-1 MUST check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.
V1: The handheld gives 9 bodies, 0 overlaps and a tightest gap of 0.2 mm.
