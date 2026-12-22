---
id: R-FEAT-032
title: Print a zigzag spring in place
status: active
version: 0.20.18
rev: 2
page: REQ.FEAT
slot: reqs
order: 32
requires: [R-FEAT-009]
source: [F-FEAT-12.AC1, F-FEAT-12.C3, F-FEAT-12.C6, F-FEAT-12.AC6, F-FEAT-12.AC7]
constrained_by: [A-EVAL-1, A-KERN-1, A-PROF-1, A-UI-1]
design: [SCR-MODEL-15.E3, SCR-MODEL-15.S3]
hash: 348a36525949
pins: [specification@0.20.9]
refs: [A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST connect a moving and a fixed body by a zigzag strip with the given number of turns, along the direction of travel.
C2: A-EVAL-1 MUST make the free length so that the turns do not touch after the full travel: travel + 2 × turns × strip thickness + (2 × turns − 1) × clearance at least.
C3: A-EVAL-1 MUST keep the clearance, printer.hinge by default, between the spring and everything it does not join, and between the moving and the fixed body.
C4: A-EVAL-1 MUST return one connected body, so that lever, spring and wall print in one piece.
C5: A-EVAL-1 MUST return an error when there is no room for the free length, and name the missing length.
C6: A-UI-1 MUST show the spring in its released or its compressed position, as the step's shown value says (released by default), with the moving body moved by the travel in the pressed direction (down, -z, by default).
C7: A-UI-1 MUST show a spring without room for its turns and travel as a red ghost with the missing length of C5, and MUST NOT add it.
V1: The toaster's lever spring is made and its gaps are measured.
