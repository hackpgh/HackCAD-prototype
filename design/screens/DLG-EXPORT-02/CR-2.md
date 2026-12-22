---
id: DLG-EXPORT-02.CR-2
target: DLG-EXPORT-02
kind: correction
version: 0.16.12
date: 2026-12-22
issue: "#71"
summary: "as built (#71): Polylines box beside the DXF version; contours numbered Outline, Hole n, Line n, Engraving n; a separate green check mark; Export closes the dialog, Open with… disabled; gaps only up to 1 mm; choices remembered for the project (I3); mockup brought in line"
pins: [definition@0.11.1]
from: 6a799acce9df
to: 83e922739d29
---

## Clauses

@ E1 edit
~ "Format" choice "DXF" / "SVG" | — | keeps the other options when [-changed-]{+changed; the format chosen in DLG-EXPORT-01, else the last one of the project, else the profile's+}
@ E2 edit
~ "DXF version" choice "2000" / [-"R12"-]{+"R12", and "Polylines"+} | — | DXF [-only;-]{+only, disabled for SVG;+} 2000 at [-first-]{+first; "Polylines" writes splines and ellipses as short straight lines within 0.01 mm, as R12 always does+}
@ E5 edit
~ Operation list: each contour with{+ a sample of its line, its name and+} "Cut", "Score", "Engrave" or "Leave out" | the [-contours-]{+contours, named Outline, Hole 1, Line 1 or Engraving 1 in the order they are found+} | a click on a contour in the preview selects its [-row-]{+row; outlines, holes and lines with a gap are proposed "Cut", other lines and engraved recesses "Engrave"+}
@ E6 edit
~ "Kerf" [-field-]{+field, in mm from 0 to 5, with a sample of the dashed kerf line+} | the profile | the cut's width; 0 means no offset
@ E7 edit
~ Contour check, such as "6 closed · 0 open" | the outline | {+in green with a +}green check mark{+ before it+} when all are [-closed-]{+closed; left-out contours are not counted+}
@ E8 replace
- "Export" and "Open with…" buttons | — | —
+ "Export" and "Open with…" buttons, beside Cancel | — | "Export" asks where to save, writes the file and closes the dialog; it is disabled, with the reason as its tip, while a contour is too narrow or open lines are not ticked; "Open with…" is disabled, its tip saying it comes in a later version
@ S1 edit
~ state open loop:{+ open ends at most 1 mm apart+} → the gap is drawn in red with its size; E7 turns red; "Join" [-appears-]{+appears; ends further apart are a line drawn so on purpose+}
@ S5 edit
~ state kerf too wide: the offset makes a contour vanish {+or cross itself +}→ [-"The-]{+"‹contour›: the+} 2 mm slot is narrower than the [-cut"-]{+cut." below the list,+} and the contour is [-marked-]{+drawn in red; contours that lie on each other or cross are named there too, without stopping the export+}
@ S6 edit
~ state not flat: the chosen face is curved → "Pick a flat face or a [-sketch"-]{+sketch"; a missing sketch or a failed step is named the same way; the preview stays empty and "Export" is disabled+}
@ I1 edit
~ entry: DXF or SVG in [-DLG-EXPORT-01,-]{+DLG-EXPORT-01 with a flat face selected,+} or right-click a [-flat-]{+face+} [-face-]{+in the view+} or {+a +}sketch{+ in the model tree+} ▸ [-Export-]{+"Export+} for [-cutting-]{+cutting…"+}
@ I3 insert after I2
+ the choices (profile, format, version, polylines, kerf, folder and each contour's operation) are remembered for the project on this computer

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -31,3 +31,3 @@
         FormRow("Format:") { Choice(items: ["DXF", "SVG"], now: "DXF").id("E1"); Callout(1) }
-        FormRow("DXF version:") { Choice(items: ["2000", "R12"], now: "2000").id("E2"); Callout(2) }
+        FormRow("DXF version:") { HStack(spacing: 8) { Choice(items: ["2000", "R12"], now: "2000"); CheckBox("Polylines") }.id("E2"); Callout(2) }
         FormRow("Profile:") { ComboBox(items: ["HackPGH laser", "Plain"], currentText: "HackPGH laser").frame(width: 150).id("E3"); Callout(3) }
@@ -38,7 +38,7 @@
         Contour(line: "DLG-EXPORT-02/cut.svg", name: "Outline", now: "Cut")
-        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Stop button hole", now: "Cut")
-        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Display window", now: "Cut")
-        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Speed knob hole", now: "Cut")
-        Contour(line: "DLG-EXPORT-02/score.svg", name: "Speed knob ring", now: "Score")
-        Contour(line: "DLG-EXPORT-02/engrave.svg", name: "Label frame", now: "Engrave")
+        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Hole 1", now: "Cut")
+        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Hole 2", now: "Cut")
+        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Hole 3", now: "Cut")
+        Contour(line: "DLG-EXPORT-02/score.svg", name: "Hole 4", now: "Score")
+        Contour(line: "DLG-EXPORT-02/engrave.svg", name: "Hole 5", now: "Engrave")
       }
@@ -48,3 +48,3 @@
   }
-  HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Open with…"); PushButton("Export", default: true).state(.focused) }.id("E8"); Callout(8) }
+  HStack(spacing: 8) { Spacer(); PushButton("Cancel"); HStack(spacing: 8) { PushButton("Open with…").disabled(); PushButton("Export", default: true).state(.focused) }.id("E8"); Callout(8) }
 }
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 "Leave out" and the tick in S4 are assumed. The sources say open loops are flagged, not what happens if the member continues.
+
+**As built (#71).** The contours are numbered (Outline, Hole 1, Line 1, Engraving 1) rather than named after what they are, because a sketch has no names for its loops. The check mark is a mark of its own before the count. The dialog closes when the file is written; the choices are remembered for the project (I3). "Open with…" is shown disabled until a program can be chosen.
```
