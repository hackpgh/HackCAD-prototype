---
id: DLG-PRINT-01.CR-2
target: DLG-PRINT-01
kind: correction
version: 0.16.1
date: 2026-12-20
issue: "#48"
summary: "as built (#48): printer profiles in layers (shipped, space, member), the gap message 'No printer is chosen', the bed check of every body in the status bar of 3D print projects, Orient to come, five clearance rows in the picker"
pins: [definition@0.11.0]
from: ec7a0e7df44a
to: b08b7ccefbc2
---

## Clauses

@ E1 edit
~ Printer list | [-shipped-]{+shipped, space+} and [-space-]{+the member's own+} profiles | one card per printer with picture, name, {+and +}bed size{+ and slots in one line+} ("250 × 210 × 220 [-mm")-]{+mm+} [-and-]{+·+} [-slots-]{+1+} [-("1 slot", "4 slots");-]{+slot");+} single [-choice-]{+choice; the member's own copy of a printer takes the place of its card+}
@ E2 edit
~ Profile details | the selected profile | {+name, whose profile it is ("Comes with HackCAD", "A profile of the space", "Your own profile"), +}build volume, nozzle, slots, and where [-each-]{+the+} [-number-]{+numbers+} [-comes-]{+come+} from
@ E3 edit
~ Clearances table | the selected profile | rows "Tight · press [-fits",-]{+fits" (printer.press),+} "Normal · sliding [-fits",-]{+fits" (printer.slip), "Running · turning parts" (printer.run),+} "Loose · print-in-place hinges" {+(printer.hinge) +}and "Clearance · drop-in [-parts",-]{+parts" (printer.clear),+} each with its value, its name [-(printer.press-]{+and+} [-…)-]{+where+} [-and-]{+it comes from: "Prusa MK4 profile", "edited, 20 Dec" or+} "from Test fit, 3 Dec"[- when measured-]
@ S2 edit
~ state read-only: a shipped or space profile → values are plain text; {+beside +}E4[- explains-] "Saved as your own copy"
@ I1 edit
~ entry:[- click the printer chip on the Print tab,-] "Printer" in search, or the bed-check message in the status bar{+ (the printer chip of the Print tab comes with SCR-PRINT-01)+}
@ I3 edit
~ Esc or Cancel → closes with the project's printer [-unchanged-]{+unchanged; clearances saved before stay saved+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -28,5 +28,4 @@
       VStack(spacing: 8) {
-        PrinterCard(picture: "DLG-PRINT-01/bedslinger.svg", name: "Prusa MK4", bed: "250 × 210 × 220 mm", slots: "1 slot")
-        PrinterCard(picture: "DLG-PRINT-01/enclosed.svg", name: "Bambu P1S + AMS", bed: "256 × 256 × 256 mm", slots: "4 slots")
-        PrinterCard(picture: "DLG-PRINT-01/bedslinger.svg", name: "My Prusa MK4", bed: "250 × 210 × 220 mm", slots: "1 slot", selected: true)
+        PrinterCard(picture: "DLG-PRINT-01/bedslinger.svg", name: "Prusa MK4", bed: "250 × 210 × 220 mm · 1 slot", slots: "", selected: true)
+        PrinterCard(picture: "DLG-PRINT-01/enclosed.svg", name: "Bambu P1S + AMS", bed: "256 × 256 × 256 mm · 4 slots", slots: "")
       }
@@ -36,3 +35,3 @@
     VStack(alignment: .leading, spacing: 8) {
-      HStack(spacing: 8) { Text("My Prusa MK4").bold(); Callout(2) }
+      HStack(spacing: 8) { Text("Prusa MK4").bold(); Text("Your own profile").foregroundStyle(.secondary); Callout(2) }
       TableWidget(columns: ["Setting", "Value", "From"], rows: [["Build volume", "250 × 210 × 220 mm", "Prusa MK4 profile"], ["Nozzle", "0.4 mm", "Prusa MK4 profile"], ["Slots", "1", "Prusa MK4 profile"]]).id("E2")
@@ -41,4 +40,5 @@
         ["Tight · press fits", "0.05 mm", "printer.press", "Prusa MK4 profile"],
-        ["Normal · sliding fits", "0.22 mm", "printer.slip", "from Test fit, 3 Dec"],
-        ["Loose · print-in-place hinges", "0.3 mm", "printer.run", "from Test fit, 3 Dec"],
+        ["Normal · sliding fits", "0.15 mm", "printer.slip", "edited, 20 Dec"],
+        ["Running · turning parts", "0.22 mm", "printer.run", "Prusa MK4 profile"],
+        ["Loose · print-in-place hinges", "0.3 mm", "printer.hinge", "from Test fit, 3 Dec"],
         ["Clearance · drop-in parts", "0.25 mm", "printer.clear", "Prusa MK4 profile"]]).id("E3")
@@ -48,3 +48,3 @@
   }
-  HStack(spacing: 8) { Spacer(); PushButton("Use this printer", default: true).state(.focused).id("E5"); Callout(5) }
+  HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Use this printer", default: true).state(.focused).id("E5"); Callout(5) }
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Where a member says which printer they will use, and where the numbers behind fits live. Clearances are edited here and nowhere else, because they describe the machine and not the project.
+
+As built, every card shows the picture of the 3D print project type; pictures of each kind of printer (the bed slinger and the enclosed printer of the mockup) are still to come. A member who saves changed clearances gets their own copy of that printer, which takes the place of the shipped or shared card in their list under the same name; the details then say "Your own profile". Only the gaps that changed are marked edited, with the day.
```
