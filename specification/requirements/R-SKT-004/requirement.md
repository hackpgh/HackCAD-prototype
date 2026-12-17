---
id: R-SKT-004
title: A 200-entity sketch solves within one frame
status: active
version: 0.8.6
rev: 3
page: REQ.SKT
slot: reqs
order: 4
source: [F-SKT-3.C3, F-SKT-2.C3]
constrained_by: [A-BLD-1, A-SOLV-1]
requires: [R-SKT-003]
hash: 2f9a2c3d3dac
refs: [A-BLD-1, A-SOLV-1]
pins: [specification@0.10.15]
---

C1: A-SOLV-1 MUST complete a drag step of a 200-entity sketch in under 16 ms at the 95th percentile on the hardware floor.
C2: A-BLD-1 MUST fail the build when the sketch benchmark's median is more than 10% slower than its recorded baseline.
V1: The benchmark prints its median and 95th percentile and compares them with the budget and the baseline.
