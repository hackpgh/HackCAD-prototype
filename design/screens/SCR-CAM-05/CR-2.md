---
id: SCR-CAM-05.CR-2
target: SCR-CAM-05
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: "Board milling as built (#100): a board comes from the files of its layers through a panel of its own, Import copper layers; the isolation is changed in the panel and worked out at once, narrow gaps are listed with their widths and one button names the bit or depth that fits; what needs a board drawn in HackCAD and the height map are marked as not built"
pins: [definition@0.12.4]
from: 4884ec3eea45
to: 66ef96f8453a
---

## Clauses

@ E1 edit
~ Source | board [-or files -]| [-Board-]{+For a board of the project its+} name with a link [-mark,-]{+mark;+} [-or-]{+a board from files is a part of+} the [-imported-]{+project,+} [-copper,-]{+whose+} [-hole-]{+files+} [-and-]{+Import+} [-outline-]{+copper+} layers{+ (DLG-CAM-07) read+}
@ E3 edit
~ Isolation | V-bit | [-Bit,-]{+Bit+} [-depth,-]{+with+} [-passes-]{+"Choose another", then "Depth", "Passes", "Overlap"+} and [-overlap,-]{+the speeds, each change worked out at once,+} with the resulting width, such as "3 passes · clears 0.31 mm"
@ E4 edit
~ Narrow gaps | board and bit | "2 gaps are narrower than the bit's 0.15 mm cut", marked on the [-board,-]{+board and listed+} with [-Use-]{+their widths;+} a{+ button names the+} finer bit [-and-]{+or the smaller depth that fits, if there is one; for a board of the project also+} Go to the board
@ S1 edit
~ state no board: opened from CAM with nothing selected → [-"Choose a board, or import-]{+Import+} copper [-layers"-]{+layers (DLG-CAM-07) opens+}
@ I1 replace
- entry: Mill this board on a board, or Import copper layers in the CAM toolbar
+ entry: Import copper layers in the CAM toolbar, or Mill this board on a board; the isolation opens when its job is made, and by a click on it in the job

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -44,2 +44,3 @@
       }
+      Link("Choose another", destination: "#")
       Text("3 passes · clears 0.31 mm")
@@ -50,4 +51,4 @@
       AmberLine(text: "2 gaps are narrower than the bit's 0.15 mm cut")
-      HStack(spacing: 10) { Link("Gap 1", destination: "#"); Link("Gap 2", destination: "#") }
-      HStack(spacing: 6) { PushButton("Use a finer bit"); PushButton("Go to the board") }
+      VStack(alignment: .leading, spacing: 2) { Text("Gap 1 · 0.12 mm wide, the bit cuts 0.15 mm"); Text("Gap 2 · 0.14 mm wide, the bit cuts 0.15 mm") }
+      HStack(spacing: 6) { PushButton("Use 10° engraver: it cuts 0.12 mm wide"); PushButton("Go to the board") }
     }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The whole board sequence, made in one action and still open to change.
+
+**As built (#100).** The sequence (E2) is the list of the job that every machining job has, and a click on an isolation opens E3 and E4 beside it. A board comes from files, through Import copper layers (DLG-CAM-07). A board drawn in HackCAD as the source, with E1, E5, S2, S3, Mill this board and Go to the board, is not built yet, nor is the height map (E6).
```
