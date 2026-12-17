---
id: R-APP-906
title: Tutorial steps run as scripts in the real window
status: active
version: 0.6.1
rev: 2
page: REQ.APP
slot: reqs
order: 906
source: [A-TEST-1.K1, ADR-7, SRC-29#p1, SRC-29#p7, SRC-25#p2, SRC-27#p2, SRC-24#p2]
constrained_by: [A-TEST-1, A-UI-1, A-API-1]
requires: [R-APP-902, R-APP-916]
hash: 1a7c57a2025a
refs: [A-API-1, A-TEST-1]
pins: [specification@0.10.15]
---

C1: A-TEST-1 MUST register one ctest case per scripted step named `acceptance.<tutorial>.<nn>` with the label `acceptance`
C2: A-TEST-1 MUST act only by mouse and key events on controls found by object name
C3: A-TEST-1 MUST wait for the event that ends a rebuild instead of a fixed delay
C4: A-TEST-1 MUST run a step that depends on earlier steps on its own, from the saved result of the step before it, or by replaying the earlier steps when there is none
C5: A-TEST-1 MUST report for a failed step the tutorial, the step, the control or value checked, and the expected and actual values
C6: A-TEST-1 MUST include passing scripts for step 1 of S2, S7 and S8 on macOS, Linux and Windows
C7: A-TEST-1 MUST read results only with `hc_query` of A-API-1
C8: A-TEST-1 MUST fail a step after waiting 30 s, naming what it waited for
V1: `ctest --test-dir build -L acceptance` runs `acceptance.S2.01`, `acceptance.S7.01` and `acceptance.S8.01`; removing the Create button's action fails all three
