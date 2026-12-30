---
id: R-APP-030
title: Open the last autosave of a damaged file
status: active
version: 0.21.0
rev: 0
page: REQ.APP
slot: reqs
order: 30
hash: 52d4d0f41a76
source: [SRC-45, F-APP-2.AC5]
constrained_by: [A-DOC-1, A-UI-1]
design: [SCR-SHELL-01.S5]
requires: [R-APP-007, R-APP-008]
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST offer "Open last autosave" beside the reason when a project file cannot be read and a recovery copy of that file is there, however the file was chosen, and MUST NOT offer it otherwise.
C2: A-DOC-1 MUST open the recovery copy with the changes that its journal holds after it, as R-APP-008 C2 and C3 have it, as a changed project without a file name.
C3: A-DOC-1 MUST NOT change or replace the damaged file, and MUST keep the recovery data until the opened project has been saved.
C4: A-UI-1 MUST name the date and time of the recovery copy, before and after it is opened.
C5: A-UI-1 MUST say why when the recovery copy cannot be read either, and leave the damaged file and the recovery data in place.
V1: A damaged file with, without and with a damaged recovery copy is opened.
