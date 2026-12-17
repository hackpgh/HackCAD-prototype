---
id: R-FEAT-004
title: Offer to take the matching regions too
status: active
version: 0.10.35
rev: 1
page: REQ.FEAT
slot: reqs
order: 4
requires: [R-FEAT-002]
source: [F-FEAT-1.AC2]
constrained_by: [A-KERN-1, A-UI-1, A-SOLV-1, A-DOC-1]
design: [SCR-MODEL-05.S5]
hash: b3ee0d34512f
pins: [specification@0.10.28]
refs: [A-DOC-1, A-KERN-1, A-UI-1]
---

C1: A-KERN-1 MUST find the regions of the same sketch that have the same shape as the picked one, also turned or mirrored, within 0.001 mm.
C2: A-UI-1 MUST show "Select the matching one too?" for one match and "Select all 4 matching regions?" (with the count) for more, with Yes and No.
C3: A-UI-1 MUST ask once per picked region and close the question when the member picks another region, drags or types.
C4: A-DOC-1 MUST store the accepted regions as separate references, so that they stay selected when their shapes become different later.
V1: Two mirrored slots are offered; a slightly longer one is not.
