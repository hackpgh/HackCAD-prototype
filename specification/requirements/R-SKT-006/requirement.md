---
id: R-SKT-006
title: A sketch follows its face and survives losing it
status: active
version: 0.19.7
rev: 3
page: REQ.SKT
slot: reqs
order: 6
source: [F-SKT-1.C3, F-SKT-1.C4, F-SKT-1.AC2, F-SKT-1.AC4]
constrained_by: [A-DOC-1, A-EVAL-1, A-UI-1]
requires: [R-SKT-005]
design: [SCR-SKETCH-01.S7]
hash: 43b73717201e
pins: [specification@0.19.16]
refs: [A-DOC-1, A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST recompute the sketch plane on every rebuild from its face as the body stood before the sketch, before the sketch's own features are built, so that the sketch and every feature built from it lie where the sketch was drawn whatever a later step does to that face.
C2: A-EVAL-1 MUST keep the geometry's coordinates relative to the sketch plane when the plane moves.
C3: A-DOC-1 MUST keep a sketch whose face can no longer be found, with all its geometry and constraints, at its last known plane and with the status `face lost`; a step after the sketch that fails MUST NOT give it that status or move it.
C4: A-UI-1 MUST show the banner "This sketch lost its face" with the button Pick a new face on a sketch with the status `face lost`.
C5: A-DOC-1 MUST attach a sketch to a newly picked planar face as one undo step, keeping its geometry and constraints.
C6: A-DOC-1 MUST attach a sketch with the status `face lost` to its face again, and clear the status, when that same face returns.
C7: A-DOC-1 MUST NOT attach a sketch to another face in place of one it cannot find.
V1: The face is moved, resized and removed in turn; the sketch moves, moves, and is kept and flagged.
