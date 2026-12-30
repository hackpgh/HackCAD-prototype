---
id: R-CAM-014
title: Countersink, engrave and V-carve
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 14
source: [F-CAM-2.C2, F-CAM-3.AC2]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E2, SCR-CAM-02.E8]
requires: [R-CAM-009]
hash: 46ca82e360d0
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST set a countersink's depth so that its diameter at the surface matches the hole's countersink diameter within 0.05 mm, for the angle of the bit that is used.
C2: A-CAM-1 MUST engrave a line along its centre at the depth that gives the line's width, taking the bit's angle and tip width into account.
C3: A-CAM-1 MUST V-carve closed shapes by varying the depth so that the bit touches both edges.
C4: A-CAM-1 MUST NOT cut outside the shape by more than 0.02 mm.
C5: A-CAM-1 MUST limit every V-cut to the bit's cutting length and to the stock's thickness less 1 mm.
C6: A-CAM-1 MUST flatten the floor at that depth.
C7: A-CAM-1 MUST report where a floor was flattened.
C8: A-CAM-1 MUST report lines narrower than the bit's tip as "will be wider than drawn", with both widths.
V1: A 60 degree bit engraves the fence scale's 0.02 in lines at 0.44 mm deep.
