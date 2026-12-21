---
id: R-FEAT-005
title: Revolve a profile
status: active
version: 0.14.10
rev: 2
page: REQ.FEAT
slot: reqs
order: 5
requires: [R-FEAT-002]
source: [F-FEAT-1.AC5, F-FEAT-1.AC8]
constrained_by: [A-KERN-1, A-EVAL-1, A-UI-1]
design: [SCR-MODEL-13.E1, SCR-MODEL-13.E2, SCR-MODEL-13.E3, SCR-MODEL-13.E9, SCR-MODEL-13.S1, SCR-MODEL-13.S2]
hash: b335239219e7
pins: [specification@0.19.16]
refs: [A-EVAL-1, A-UI-1, R-FEAT-002]
---

C1: A-EVAL-1 MUST revolve one or more closed regions of a sketch around a line of that sketch, one of its two axes or an axis of the origin that lies in its plane, by more than 0° and up to 360°.
C2: A-EVAL-1 MUST accept a profile that touches the axis along a line or in a point, and make a solid without a hole there.
C3: A-EVAL-1 MUST return an error when the profile crosses the axis or the axis is not in the plane of the profile.
C4: A-EVAL-1 MUST support the four operations with the rules of R-FEAT-002.
C5: A-UI-1 MUST ask for the profile and then for the axis, take the sketch's only construction line as the axis by itself, and preset 360°.
C6: A-UI-1 MUST offer the X, Y and Z lines of the origin and the sketch's own x and y as axes to click, light the one under the pointer, and say in the hint bar why a click took nothing.
V1: A cylinder, a ring and a turned leg are compared with hand calculations.
