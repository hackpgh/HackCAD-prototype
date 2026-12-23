---
id: R-LIB-007.CR-1
target: R-LIB-007
kind: correction
version: pending
date: 2026-12-23
issue: "#58"
summary: "as built (#58): the local copy keeps the files and pictures are drawn from it; the update is offered in the model tree's menu and is one step of undo; a faulty file is also named on the rail"
from: 451f1ee6d874
to: 7dbdaca1fc6f
---

## Clauses

@ C5 edit
~ A-LIB-1 MUST keep a local copy of the [-last read list and pictures-]{+files+} of the space [-library,-]{+library as last read, in the member's folder,+} and[- show them marked "offline"-] when the folder cannot be [-reached.-]{+reached show its parts from that copy, with their pictures drawn from it, marked "offline".+}
@ C6 edit
~ A-LIB-1 MUST NOT change a project when a library part gets a [-new-]{+newer+} version, and MUST offer "Update to version <n>" [-for-]{+in+} [-it.-]{+the menu of the part's row in the model tree; the update is one step of undo.+}
@ C7 edit
~ A-LIB-1 MUST skip a faulty file, write its fault to the log, {+name it on the rail, +}and show all others.

## Files

(none)
