---
id: DLG-ELEC-07.CR-2
target: DLG-ELEC-07
kind: correction
version: pending
date: 2026-12-30
issue: 121
summary: "Reference board as built: holes in a rectangle or at measured places, ports by edge and place, a refused hole is named in a sentence; the photo page is not built yet (#121)"
pins: [definition@0.12.4]
from: 25aa1752a3ce
to: e9190095a036
---

## Clauses

@ E2 edit
~ Mounting holes | [-number,-]{+"None" to start, "4 in a rectangle" with+} spacing in both directions, {+or "At measured places" with one row per hole, and the +}diameter | four holes {+are +}centred on the [-board-]{+board;+} [-by-]{+they+} [-default;-]{+become rows of measured places, where+} each can be moved
@ E3 edit
~ Ports | one row per port | added by clicking a board [-edge;-]{+edge or with a button;+} name,{+ edge, place along the edge,+} width, height and height above the board
@ E4 edit
~ Tallest part | above and below the board | used for the [-case-]{+space+} [-height-]{+that the board needs; not drawn as a body+}
@ E5 edit
~ Photo | `.jpg`, `.png`, `.heic` | a page of its own: "Take the photo from straight above, with a ruler beside the board."{+ Not built yet (#124)+}
@ E6 edit
~ Ruler line | two points on the ruler and the length between them | sets the [-scale-]{+scale. Not built yet (#124)+}
@ E7 edit
~ Trace tools | outline, hole, port | drawn over the photo; each stays [-editable-]{+editable. Not built yet (#124)+}
@ E8 edit
~ True size | the board's measured length | corrects the scale: "You traced 98.6 mm. Type the real length."{+ Not built yet (#124)+}
@ S1 edit
~ state hole off the board: → {+a sentence names +}the hole [-is-]{+and+} [-red-]{+its+} [-with-]{+place,+} [-"This-]{+such+} [-hole-]{+as "Hole 1+} is outside the [-board."-]{+board", and OK is disabled+}
@ S2 edit
~ state no scale yet: → trace tools are disabled with "Mark the ruler first."{+ Not built yet (#124)+}
@ S3 edit
~ state ruler and true size disagree by more than 3%: → "The photo may be tilted. Check the ruler line." ; the typed size is [-used-]{+used. Not built yet (#124)+}
@ I3 edit
~ exit: the photo is not kept in the project unless "Keep the photo" is [-ticked-]{+ticked. Not built yet (#124)+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -35,3 +35,3 @@
     VBoxLayout(spacing: 5) {
-      HBoxLayout(spacing: 5) { Label("Number:"); SpinBox(value: 4); Label("Diameter:"); LineEdit("3.2 mm") }
+      HBoxLayout(spacing: 5) { ComboBox(items: ["None", "4 in a rectangle", "At measured places"], currentText: "4 in a rectangle"); Label("Diameter:"); LineEdit("3.2 mm") }
       HBoxLayout(spacing: 5) { Label("Spacing:"); LineEdit("92 mm"); Label("×"); LineEdit("62 mm") }
@@ -41,3 +41,4 @@
     HBoxLayout(spacing: 6) { Label("Ports").bold(); Callout(3) }
-    TableView(columns: ["Name", "Width", "Height", "Above"], rows: [["Power", "12 mm", "11 mm", "0 mm"], ["USB", "12 mm", "11 mm", "0 mm"]], selection: [1], rowHeaders: false).id("E3")
+    TableView(columns: ["Name", "Edge", "At", "Width", "Height", "Above"], rows: [["Power", "Left", "15", "12", "11", "0"], ["USB", "Left", "45", "12", "11", "0"]], selection: [1], rowHeaders: false).id("E3")
+    HBoxLayout(spacing: 5) { PushButton("Add port"); PushButton("Remove port") }
     Text("Above = height above the board").font(.caption).foregroundStyle(.secondary)
```
