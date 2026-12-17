---
id: R-TYPE-009
title: Guided mode belongs to the member
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 9
source: [F-TYPE-4.AC1, F-TYPE-4.AC3, F-TYPE-4.AC4, F-TYPE-4.C1, F-TYPE-4.C5, F-TYPE-4.C6, SRC-16#p11, SRC-16#p35]
constrained_by: [A-UI-1, A-HELP-1]
design: [DLG-SHELL-03.E3, DLG-SHELL-03.S1, UC-SHELL-08]
requires: [R-TYPE-004]
hash: fafede292dce
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST have guided mode on for a member who has no stored setting.
C2: A-UI-1 MUST switch guided mode with G, the Help menu and Settings, at once and in every workspace.
C3: A-UI-1 MUST store guided mode, hint progress, theme, scale, language, navigation and toolbar choices in the member's profile folder: a configured folder, such as one on the network drive, or else the system's per-user settings folder.
C4: A-UI-1 MUST keep working with a local copy when the profile folder cannot be reached, and write the changes when it is back, the newest change of each setting winning.
C5: A-UI-1 MUST NOT store any member setting in a project file.
C6: A-HELP-1 MUST change only hints, step cards and the defaults of pictures and dimension style with guided mode; commands and their results MUST be the same with it on and off.
V1: The same script with guided mode on and off gives identical documents.
