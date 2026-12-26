---
id: F-APP-1
title: Projects and .hackcad documents
status: active
version: 0.12.1
rev: 1
page: FEAT.APP
slot: features
order: 1
source: [SRC-15#p18, SRC-15#p19, SRC-15#p38, SRC-15#p46, SRC-15#p48, SRC-16#p10]
hash: fae3b6196ce6
refs: [UC-1, UC-2, UC-3]
---

G1: A member keeps a whole project in one local file that opens anywhere, stays editable and never goes out of date.
C1: A project is one `.hackcad` file on the member's own disk or network drive; no account or server is involved. Must.
C2: The file stores what the member did (parameters, features, sketches, assemblies, drawings), and the shapes are rebuilt from it. Must.
C3: Each project works in millimetres or inches, chosen when it is created and changeable later (AP-3). Must.
C4: A member can type a value in any unit, in any project, and it is converted (25mm, 1-3/8, 1 3/8in, 0.75"). Must.
C5: Files written by an older HackCAD open in a newer one; data written by a newer HackCAD survives a save in an older one. Must.
C6: Library parts used in a project travel inside its file, so it opens without the library or a network. Must.
C7: The start of the app offers the member's recent projects and starter templates (box, enclosure, bracket). Should.
AC1: A saved project that is closed and reopened has the same parameters, history and names, and every body has the same volume to within 0.001 % (UC-2).
AC2: In a project set to inches, typing 25mm gives a length of exactly 25 mm, and switching the project to millimetres changes no size (UC-1).
AC3: A project saved by every earlier released file format opens and rebuilds without an error (UC-2).
AC4: Saving an unchanged project twice gives the same document text, and changing one feature changes only that feature's entry (UC-2).
AC5: A project using a library part opens with that part intact on a computer with no network and no library folder (UC-2).
AC6: The ten most recent projects are listed newest first, and one whose file has gone is marked instead of failing (UC-3).
AC7: The start screen offers the templates box, enclosure and bracket and those of each project type, and each opens as a new, unsaved project that leaves the template unchanged (UC-3).
