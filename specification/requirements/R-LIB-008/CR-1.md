---
id: R-LIB-008.CR-1
target: R-LIB-008
kind: correction
version: pending
date: 2026-12-23
issue: "#58"
summary: "as built (#58): the local copy keeps the files and pictures are drawn from it; the update is offered in the model tree's menu and is one step of undo; a faulty file is also named on the rail"
from: 5c86fd591ccf
to: d3031fc776a1
---

## Clauses

@ C2 edit
~ A-LIB-1 MUST treat as admin who can write to the approved folder of the space library, by the permissions of the network [-drive.-]{+drive: HackCAD tries to make a file there.+}
@ C3 edit
~ A-UI-1 MUST let the admin [-try-]{+see+} the part [-and-]{+built in each of+} its [-settings,-]{+sizes with its settings and what changed,+} approve it, or return it with a reason that is not empty.
@ C6 edit
~ [-A-PROF-1-]{+A-LIB-1+} MUST hold the space's setting "Ask for approval", on by [-default;-]{+default, in the approved folder, so that only the admin changes it;+} when it is off, parts MUST go to the shelf at once.
@ C7 edit
~ A-LIB-1 MUST keep the earlier version of a part that is replaced, [-so-]{+and+} [-that-]{+let the admin bring+} it [-can-]{+back+} [-be-]{+from+} [-brought-]{+the+} [-back.-]{+part's details.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Two accounts with different folder rights.
+
+**As built.** The folders for requests and earlier versions are plain folders of the drive: whoever can read the drive can read them. HackCAD shows a request only to its owner and the admin; it does not hide the files. The owner of a request is the name of the computer account that sent it.
```
