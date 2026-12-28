---
id: R-LIB-016
title: Router bases by model, or measured by the member
status: active
version: pending
rev: 1
page: REQ.LIB
slot: reqs
order: 16
requires: [R-LIB-002, R-FEAT-016]
source: [F-LIB-1.AC4, F-LIB-1.AC5, F-LIB-1.C5]
constrained_by: [A-LIB-1, A-UI-1, M-LIB-1]
design: [SCR-LIB-01.E7, DLG-LIB-03]
hash: 60b1533a5164
pins: [specification@0.21.3]
refs: [A-LIB-1, A-UI-1]
---

C1: A-LIB-1 MUST ship a Router bases shelf with bases and insert plates by maker and model, each with plate size, centre opening and a source with the date it was checked, and each base also with its hole pattern and screw size; a model whose holes or screw no source states is left out.
C2: A-UI-1 MUST offer the hole pattern of a listed base in the Hole tool, centred on a picked round edge or point, in a project whose shelves include Router bases.
C3: A-UI-1 MUST let a plate be described as round or rectangular with size, corner radius, thickness, up to 12 holes (on a bolt circle or by X and Y), hole size and centre opening, with a picture to scale that marks the measure to take next.
C4: A-LIB-1 MUST compute the bolt circle from the distance between the outer edges of two opposite holes as that distance minus the hole diameter.
C5: A-UI-1 MUST keep Save off and name the first missing measure, and mark a hole outside the plate red.
C6: A-LIB-1 MUST save the plate to My library as a part with a footprint and the source "Measured by me, <date>".
V1: A plate is measured from known numbers and compared with a listed one.
