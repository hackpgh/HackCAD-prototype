---
id: R-XCH-003.CR-1
target: R-XCH-003
kind: correction
version: 0.20.5
date: 2026-12-21
issue: "#51"
summary: "as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues"
from: 4497837b4363
to: a1c52e0bcd64
---

## Clauses

@ C5 edit
~ A-UI-1 MUST name files `‹project›-‹body›.‹ext›` and suggest the {+folder of the last export of this project, or else the +}project file's folder;{+ a project without a file is `untitled` and suggests the folder of the last project;+} equal names get `-2`, `-3` and so [-on,-]{+on in the order of the project, also when they differ only in capital letters,+} and characters a file name cannot hold become `-`.
@ C7 edit
~ A-UI-1 MUST ask before replacing files, run the export in the background with "Cancel", and leave no partial file after a cancel or [-failure.-]{+failure: each file is written beside its place first and all take their places together, and what was there comes back when one cannot.+}

## Files

(none)
