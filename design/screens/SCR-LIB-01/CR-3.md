---
id: SCR-LIB-01.CR-3
target: SCR-LIB-01
kind: correction
version: pending
date: 2026-12-23
issue: "#58"
summary: "as built (#58): the local copy keeps the files and pictures are drawn from it; the update is offered in the model tree's menu and is one step of undo; a faulty file is also named on the rail"
pins: [definition@0.11.2]
from: 075373d0a0ec
to: 8763f0676cd8
---

## Clauses

@ E4 edit
~ Details | a page of the rail in place of the cards: name, picture, size list, the settings of the chosen size, the insert choice, "Dimensions from …" naming the source as plain text, [-and -]"Back to the [-parts"-]{+parts", and for the admin on a space part with a kept earlier version "Bring back version <n>"+} | —
@ E8 replace
- My library / Space / Built-in | filter chips | all on by default.
+ My library / Space / Built-in | filter chips under the search | all on by default; Space is off, and its tip says why, when no space folder is chosen; for the admin a badge after Space with the number of parts waiting (DLG-LIB-04 I1).
@ S4 edit
~ space library not reachable: a grey line{+ under the chips+} "Space library offline · parts already used in projects still work" and [-Retry.-]{+Retry; the shelves show the parts as last read.+}
@ S5 edit
~ [-waiting-]{+sent to the space: a line under the chips+} for [-approval:-]{+each of+} the [-owner's-]{+member's+} [-card-]{+own+} [-says-]{+parts,+} [-"Waiting-]{+"<name>: Waiting+} for [-approval";-]{+approval", or "<name>: returned · <reason>";+} other members do not see [-it.-]{+them.+}

## Files

(none)
