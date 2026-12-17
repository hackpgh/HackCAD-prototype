---
id: R-APP-913
title: All nine tutorials pass from start to end
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 913
source: [ADR-7, A-TEST-1.P1, SRC-29#p1, SRC-29#p4, SRC-21#p15]
constrained_by: [A-TEST-1]
requires: [R-APP-906, R-APP-907]
hash: aa74a7032c52
pins: [specification@0.10.28]
---

C1: A-TEST-1 MUST have a script for each of the 175 numbered steps of S1 to S9 and for step 2b of S6
C2: A-TEST-1 MUST provide one case per tutorial, `acceptance.<tutorial>.full`, that starts at the start screen and runs all its steps in one session without opening a saved result
C3: A-TEST-1 MUST pass the nine full cases on macOS, Linux and Windows on the release candidate
C4: A-TEST-1 MUST insert a library part in the full cases wherever the tutorial names one, with no stand-in body left
C5: A-TEST-1 MUST open every file that a tutorial exports with a reader for that format and check its size, count or layers
V1: Deleting one step script makes the step-list check fail, and release 1.0 has nine green full runs on each system
