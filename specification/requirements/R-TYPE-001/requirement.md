---
id: R-TYPE-001
title: The four built-in project types
status: active
version: pending
rev: 6
page: REQ.TYPE
slot: reqs
order: 1
source: [F-TYPE-1.AC6, F-TYPE-1.AC1, F-TYPE-1.AC2, F-TYPE-1.C2, F-TYPE-2.C1, SRC-15#p5, SRC-15#p6, SRC-18#p30]
constrained_by: [A-PROF-1]
design: [SCR-SHELL-01.E1, SCR-SHELL-01.E3]
requires: [R-APP-009]
hash: 85ddbf6d6de6
refs: [A-PROF-1, R-TYPE-017]
---

C1: A-PROF-1 MUST ship four type profiles with the IDs `woodworking`, `print3d`, `electronics` and `machining`, each as one data file.
C2: A-PROF-1 MUST give each profile a name, start templates, default units, its own ordered toolbar tools, which leave out the common tools of R-TYPE-017, ordered library shelves, included tool sets, a drawing template and default export formats.
C3: A-PROF-1 MUST set the default units to inch fractions for woodworking, millimetres for 3D print and electronics, and decimal inches for machining.
C4: A-PROF-1 MUST order the shelves as follows: woodworking Lumber, Sheet goods, Hardware, Router bases; 3D print Printer profiles, Hardware; electronics Boards, Components, Controls, Power, Motion; machining Metal stock, Profiles, Motion, Hardware.
C5: A-PROF-1 MUST set the default exports as follows: woodworking PDF, CSV, DXF; 3D print STL, 3MF; electronics G-code, STL; machining PDF, DXF, STEP.
C6: A-PROF-1 MUST describe five tool sets as data (Motion, Electronics, CNC toolpaths, 3D print, Casting), each with its toolbar group and shelves, and mark Electronics as included in `electronics` and 3D print in `print3d`.
C7: A-PROF-1 MUST ignore a toolbar or shelf ID that this version does not provide, and log it once.
V1: A new project of each type shows the units and shelves listed here.
