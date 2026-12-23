---
id: SCR-LIB-01.CR-4
target: SCR-LIB-01
kind: correction
version: pending
date: 2026-12-23
issue: "#59"
summary: "as built (#59): Suggest change box in the details of a shared part; the review badge counts requests and suggestions"
pins: [definition@0.11.2]
from: 8763f0676cd8
to: 0537c028b1e8
---

## Clauses

@ E6 replace
- Owner line | on shared parts | "Shared by Ana", with Suggest change.
+ Owner line | on shared parts | "Shared by Ana", with Suggest change, which opens a box under it: the suggestion's text, a changed copy chosen from the open project's parts (or none), and Send; Suggest change is off, saying why, on one's own part or a part with no owner.
@ E8 edit
~ My library / Space / Built-in | filter chips under the search | all on by default; Space is off, and its tip says why, when no space folder is chosen; for the admin a badge after Space with the number of parts [-waiting-]{+waiting, and for an owner the number of open suggestions on their parts, both counted in one badge+} (DLG-LIB-04 I1).

## Files

(none)
