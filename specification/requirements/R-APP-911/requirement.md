---
id: R-APP-911
title: Fast start on the slowest supported computer
status: active
version: pending
rev: 2
page: REQ.APP
slot: reqs
order: 911
source: [A-TEST-1.P5, F-APP-5, SRC-15#p57]
constrained_by: [A-UI-1, A-EVAL-1, A-SOLV-1]
requires: [R-APP-909]
hash: 08e4582ec122
pins: [specification@0.19.16]
refs: [A-EVAL-1, A-SOLV-1, A-UI-1]
---

C1: A-UI-1 MUST show an interactive empty document in under 3.0 s from process start on the hardware floor, as the median of five starts
C2: A-UI-1 MUST, when started with `--measure-startup`, open an empty document, print process start, window shown, core ready and first frame in milliseconds as JSON, and exit with 0
C3: A-EVAL-1 and A-SOLV-1 MUST keep `sketch_drag_200`, `preview_extrude_200` and `rebuild_50` within 16 ms, 100 ms and 1000 ms on the hardware floor
V1: The release notes of 1.0 hold the measured values of the floor machine, all within budget
