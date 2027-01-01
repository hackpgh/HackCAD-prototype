---
id: DLG-ELEC-01.CR-7
target: DLG-ELEC-01
kind: correction
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): linking a KiCad or STEP file works, from the card in Add board and from the suggestion above 50 connections; the refusals, the panel, the banner and the states after an undone reload and for a file on another computer as they are shown"
pins: [definition@0.12.4]
from: d59418f6ff34
to: 72f7559a6579
---

## Clauses

@ E3 replace
- File picker | `.kicad_pcb`, `.step`, `.stp` | shown for "Link a KiCad file"; picking a file links it at once. Not built yet (#117)
+ File picker | `.kicad_pcb`, `.step`, `.stp` | shown under the cards once "Link a KiCad file" is picked: the line "Pick a .kicad_pcb, .step or .stp file" and Browse…; Continue and a double click on the card open the same file window; the file is read at once in the background, with "Reading pocket-arcade.kicad_pcb…", and the board is linked when it is read; Cancel stops the reading
@ S3 edit
~ state file not supported: the file is from another KiCad version → "This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10. In KiCad, choose File ▸ Export ▸ STEP and link that file." with Choose another file (the numbers come from the file and the [-app). Not built yet (#117)-]{+app)+}
@ S4 edit
~ state file not readable: the file is damaged or is not a board → "HackCAD couldn't read a board in this file." with the first problem found and {+its line, and +}Choose another [-file.-]{+file;+} [-Not-]{+nothing+} [-built-]{+is+} [-yet-]{+added+} [-(#117)-]{+to the project+}
@ A1 edit
~ Tab and the arrow keys move between cards, Space picks, Enter continues; each card is announced with its name and its [-line, and a card that is not built yet says so in its tooltip-]{+line+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -44,4 +44,3 @@
     OtherState(when: "Link a KiCad file is picked", width: 310) {
-      Label("Pick a .kicad_pcb, .step or .stp file").foregroundStyle(.secondary)
-      HBoxLayout(spacing: 6) { LineEdit("pocket-arcade.kicad_pcb"); PushButton("Browse…"); Callout(3) }.id("E3")
+      HBoxLayout(spacing: 6) { Label("Pick a .kicad_pcb, .step or .stp file"); Spacer(); PushButton("Browse…"); Callout(3) }.id("E3")
     }
@@ -49,2 +48,22 @@
       HBoxLayout(spacing: 6) { PushButton("Full"); PushButton("Half", default: true); PushButton("Mini") }
+    }
+  }
+  HStack(alignment: .top, spacing: 14) {
+    OtherState(when: "The file is from another KiCad version", width: 440) {
+      HBoxLayout(spacing: 8) {
+        VBoxLayout(spacing: 4) {
+          Text("This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10.")
+          Text("In KiCad, choose File ▸ Export ▸ STEP and link that file.")
+        }
+        PushButton("Choose another file")
+      }
+    }
+    OtherState(when: "The file is damaged", width: 440) {
+      HBoxLayout(spacing: 8) {
+        VBoxLayout(spacing: 4) {
+          Text("HackCAD couldn't read a board in this file.")
+          Text("Line 412: the file ends here, but the bracket opened in line 1 is not closed. It was not saved completely.")
+        }
+        PushButton("Choose another file")
+      }
     }
```
