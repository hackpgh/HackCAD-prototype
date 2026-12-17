---
id: R-APP-006
title: Old and newer files open
status: active
version: 0.4.5
rev: 2
page: REQ.APP
slot: reqs
order: 6
source: [F-APP-1.AC3, F-APP-1.C5, SRC-15#p48]
constrained_by: [A-FILE-1]
design: [SCR-SHELL-01.S6, UC-SHELL-10.X2, UC-SHELL-10.X3]
requires: [R-APP-005]
hash: 3595078d3292
refs: [A-FILE-1]
pins: [specification@0.10.15]
---

C1: A-FILE-1 MUST upgrade an older file in memory by applying the pure functions `migrate_vN_to_vN+1` in order, from its format version to the current one.
C2: A-FILE-1 MUST provide and test one such function for every increase of the format version.
C3: A-FILE-1 MUST keep a copy of the original as `‹name›.v<N>.hackcad` beside the project before the first save in a newer format, and not overwrite an existing copy; when that is of another file, the new copy is called `‹name›.v<N>-2.hackcad`, and so on.
C4: A-FILE-1 MUST report that a file has a newer format version, with the app version that wrote it, and open it only after the member confirms.
C5: A-FILE-1 MUST keep the higher format version number, and the app version with it, when it saves a file written by a newer version.
V1: One stored sample of every released format opens and rebuilds.
