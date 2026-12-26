---
id: F-TYPE-2
title: Type profiles as data files
status: active
version: 0.3.1
rev: 1
page: FEAT.TYPE
slot: features
order: 2
source: [SRC-15#p5, SRC-15#p6, SRC-15#p19, SRC-15#p45]
requires: [F-APP-1]
design: none — a profile is a file with no screen of its own; members see its effect through F-TYPE-1 and F-TYPE-3
hash: 9931308a6a89
refs: [UC-1]
pins: [definition@0.12.1]
---

G1: A makerspace can fit the project types to its own shop without a programmer.
C1: Each project type is described by a data file: start templates, tools, units, library shelves, drawing template and export choices (PT-3). Should.
C2: A space can replace or adjust a type by placing its own file in a shared folder (PT-3). Should.
C3: A faulty file never stops the app; the built-in type is used and the fault is reported. Must.
AC1: With a space file that moves the Hardware shelf first for Woodworking, new woodworking projects on every lab computer open with Hardware first (UC-1).
AC2: With an unreadable space file, the app starts, uses the built-in type, and names the file and the fault (UC-1).
AC3: A project made with a customised type opens on a computer without that customisation with the same parameters, history and bodies, and names the missing type instead of failing (UC-1).
