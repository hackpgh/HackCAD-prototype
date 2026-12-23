---
id: R-XCH-005
title: 3MF plates and opening the slicer
status: active
version: pending
rev: 1
page: REQ.XCH
slot: reqs
order: 5
source: [F-XCH-2.AC1, F-XCH-2.AC2, F-XCH-2.AC4, F-XCH-2.C1, F-XCH-2.C3, SRC-19#p24, SRC-24#p24, SRC-16#p18]
constrained_by: [A-XCH-1, A-UI-1, M-PRT-1]
design: [DLG-EXPORT-01.E8, DLG-EXPORT-01.E9, DLG-EXPORT-01.S6, UC-EXPORT-03]
requires: [R-XCH-004]
hash: 2df9bc3f0327
pins: [specification@0.20.9]
refs: [A-UI-1, A-XCH-1]
---

C1: A-XCH-1 MUST place each body at its position and orientation on its plate when the project has plates, and side by side without overlap when it has none.
C2: A-XCH-1 MUST write all plates into one file for Bambu Studio, and one file per plate, named `‹project›-plate-‹n›.3mf`, for PrusaSlicer.
C3: A-UI-1 MUST find installed copies of Bambu Studio and PrusaSlicer where each system installs them, and let the member choose a program by hand, which is remembered on this computer.
C4: A-UI-1 MUST propose the slicer named by the chosen printer's profile.
C5: A-UI-1 MUST start the slicer with the written files on "Save and open", and only after they are complete.
C6: A-UI-1 MUST keep the saved file and say where it is when the slicer is missing or does not start.
C7: A-XCH-1 MUST place the bodies side by side when the plates are out of date, and say that they are.
V1: The toaster opens in Bambu Studio with two plates.
