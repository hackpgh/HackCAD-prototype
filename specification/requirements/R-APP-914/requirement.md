---
id: R-APP-914
title: Finished tutorial projects ship in the gallery
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 914
source: [F-LIB-3, A-TEST-1.P1, SRC-27#p27, SRC-15#p18]
constrained_by: [A-LIB-1, A-BLD-1, A-EVAL-1]
requires: [R-APP-913]
hash: 57c66769365d
pins: [specification@0.20.18]
---

C1: A-BLD-1 MUST package the nine projects saved by the `full` cases of the same version as built-in samples, each under 20 MB
C2: A-LIB-1 MUST list the nine samples with name, project type and picture without a network
C3: A-LIB-1 MUST open a sample as an unsaved copy and leave the built-in file unchanged
C4: A-EVAL-1 MUST rebuild each sample with no failed feature and no lost reference
V1: In the packaged app all nine samples open, rebuild without errors and can be edited, and the installed files are unchanged afterwards
