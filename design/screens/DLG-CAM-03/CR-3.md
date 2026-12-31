---
id: DLG-CAM-03.CR-3
target: DLG-CAM-03
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the files for the machine with a dry run first, every reason with a button, what was not checked, and a setup sheet that prints; the setup of a machine stays with #97"
pins: [definition@0.12.4]
from: ea904fa48128
to: f410ffd572e9
---

## Clauses

@ E1 edit
~ Machine and method | profile | "Shapeoko 3 XL · one file [-per-]{+for each+} setup, with a pause for each {+bit", or "one file for each +}bit"
@ E2 edit
~ File list | job and profile | Names in [-running-]{+the+} order{+ they run,+} with the setup, bits and run [-time-]{+time; it always holds the whole job, and a cut that is switched off is named in the notes above the folder+}
@ E3 replace
- Summary preview | each file's header | Stock, zero, units, tools and flip for the selected file
+ Summary preview | each file's header | How the selected file starts, under "starts with" and its name: dry run, project, setup, machine, units, blank, zero, bits and turn
@ E4 edit
~ Dry run | member and machine | [-Switch-]{+Check box+} with "Runs the whole job in air, spindle off, 10 mm or more above the blank." On [-for-]{+until the member has confirmed+} a [-first-]{+dry+} [-job,-]{+run on this machine,+} with "On because [-this-]{+nobody+} [-is-]{+has+} [-your-]{+confirmed+} [-first-]{+a+} [-job-]{+dry run of yours+} on this [-machine"-]{+machine yet."; when off it says "The files cut for real: the spindle turns and the bit goes into the blank."+}
@ E5 edit
~ Reasons list | posting checks | Replaces [-E2-]{+E2, E3+} and [-E3-]{+E6+} when posting is blocked; each line says what is wrong and has a button that opens the place to fix [-it-]{+it: Simulate, Go to the move, Open the cut, Open the setup, Open Job setup or Choose the machine+}
@ E6 replace
- Folder | space setting | The space's CNC folder by default, with Change
+ Folder | space setting | The folder cnc in the space's folder when there is one, otherwise the space's or the project's folder, with Change folder; above it what HackCAD cannot see or did not check, and that the member stays at the machine with the stop within reach
@ E8 edit
~ The dry run went well | member | Check box shown after dry-run files were saved for this [-machine-]{+machine; a change of the machine's travel, axes, units, file mode or template takes the confirmation back+}
@ S2 edit
~ state machine not ready: values are missing → [-"This-]{+every+} [-machine's-]{+missing+} [-bit-change-]{+value+} [-commands-]{+by+} [-have not been set up" or "Travel Z is missing",-]{+name,+} with{+ Choose the machine;+} Finish setup{+ comes with the machine setup of DLG-CAM-04+}
@ S6 edit
~ state older files: the job changed after posting → [-"The-]{+the+} [-files-]{+date+} [-from-]{+of+} [-14-]{+the+} [-Dec,-]{+files,+} [-10:32-]{+and+} [-no-]{+"no+} longer match this [-job"-]{+job. Do not run them."+}
@ I1 edit
~ entry: Post G-code in the toolbar or in SCR-CAM-03; it can always be opened, so that the reasons can be [-read-]{+read; the job is checked again each time and whenever a choice changes+}
@ I2 edit
~ Turning Dry run off before E8 is ticked asks "Cut for real on your first run?" with Keep dry run as the default and Cut for real as the other [-button-]{+button; the answer counts for this dialog only+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -7,15 +7,12 @@
   var name: String
-  var setup: String
-  var bits: String
-  var time: String
+  var what: String
   var selected: Bool = false
   var body: some View {
-    HStack(spacing: 8) {
-      Text(name).bold().frame(width: 170, alignment: .leading)
-      Text(setup).frame(width: 64, alignment: .leading)
-      Text(bits).frame(maxWidth: .infinity, alignment: .leading)
-      Text(time)
-    }
-    .foregroundStyle(selected ? .white : .primary).padding(7).frame(maxWidth: .infinity).background(selected ? .blue : .surface)
+    VStack(alignment: .leading, spacing: 2) { Text(name); Text(what) }
+      .foregroundStyle(selected ? .white : .primary).padding(6).frame(maxWidth: .infinity, alignment: .leading).background(selected ? .blue : .surface)
   }
+}
+struct Line: View {
+  var text: String
+  var body: some View { Text(text).font(.system(size: 12, design: .monospaced)) }
 }
@@ -25,7 +22,3 @@
   var body: some View {
-    VStack(alignment: .leading, spacing: 6) {
-      RedLine(text: text)
-      PushButton(button)
-    }
-    .padding(8).frame(maxWidth: .infinity, alignment: .leading)
+    HStack(spacing: 8) { Text(text).frame(maxWidth: .infinity, alignment: .leading); PushButton(button) }
   }
@@ -34,25 +27,30 @@
 HStack(alignment: .top, spacing: 20) {
-  VStack(alignment: .leading, spacing: 12) {
-    HStack(spacing: 8) { Text("Shapeoko 3 XL · one file per setup, with a pause for each bit").bold().id("E1"); Callout(1) }
-    HStack(spacing: 6) { Text("Files"); Callout(2) }
-    VStack(spacing: 0) {
-      FileRow(name: "router-table-top_A.nc", setup: "Setup A", bits: "T3, T1, T5, T2", time: "31 min", selected: true)
-      FileRow(name: "router-table-top_B.nc", setup: "Setup B", bits: "T1", time: "18 min")
+  VStack(alignment: .leading, spacing: 10) {
+    HStack(spacing: 8) { Text("Shapeoko 3 XL · one file for each setup, with a pause for each bit").id("E1"); Callout(1) }
+    HStack(alignment: .top, spacing: 8) {
+      VStack(spacing: 0) {
+        FileRow(name: "1. router-table-top_A-DRYRUN.nc", what: "Setup A · T3 1/8 in flat, T1 1/4 in flat upcut · 31 min", selected: true)
+        FileRow(name: "2. router-table-top_B-DRYRUN.nc", what: "Setup B · T1 1/4 in flat upcut · 18 min")
+      }
+      .frame(maxWidth: .infinity).border(.separator).id("E2").ref("F-CAM-5.AC1")
+      Callout(2)
     }
-    .frame(maxWidth: .infinity).border(.separator).id("E2").ref("F-CAM-5.AC1")
-    HStack(spacing: 6) { Text("router-table-top_A.nc starts with"); Callout(3) }
-    VStack(alignment: .leading, spacing: 4) {
-      Text("( HackCAD · router-table-top · Setup A of 2 )").font(.system(size: 12, design: .monospaced))
-      Text("( Stock 21 x 15 x 0.75 in MDF )").font(.system(size: 12, design: .monospaced))
-      Text("( Zero top, front-left corner )").font(.system(size: 12, design: .monospaced))
-      Text("( Units inches )").font(.system(size: 12, design: .monospaced))
-      Text("( Tools T3 1/8 flat · T1 1/4 flat · T5 90 V-bit · T2 60 V-bit )").font(.system(size: 12, design: .monospaced))
-      Text("( Flip on X after this file, on two pins )").font(.system(size: 12, design: .monospaced))
+    HStack(spacing: 6) { Text("router-table-top_A-DRYRUN.nc starts with"); Callout(3) }
+    VStack(alignment: .leading, spacing: 3) {
+      Line(text: "( DRY RUN: nothing is cut. Every move is 35.05 mm higher than in the )")
+      Line(text: "( job, and the spindle stays off. Do not switch it on by hand. )")
+      Line(text: "( Project router-table-top, job Job 1 )")
+      Line(text: "( Setup A, file 1 of 2 )")
+      Line(text: "( Machine Shapeoko 3 XL )")
+      Line(text: "( Units millimeters )")
+      Line(text: "( Blank 21 x 15 x 0.75 in )")
+      Line(text: "( Zero top, front-left corner )")
+      Line(text: "( T3 1/8 in flat, drawer B1, 18000 rpm )")
     }
-    .padding(10).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.separator).id("E3")
+    .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.separator).id("E3")
     HStack(alignment: .top, spacing: 8) {
       VStack(alignment: .leading, spacing: 4) {
-        Toggle("Dry run", isOn: true)
+        CheckBox("Dry run", checked: true)
         Text("Runs the whole job in air, spindle off, 10 mm or more above the blank.")
-        Text("On because this is your first job on this machine").foregroundStyle(.secondary)
+        Text("On because nobody has confirmed a dry run of yours on this machine yet.")
       }
@@ -61,24 +59,34 @@
     }
-    HStack(spacing: 8) { CheckBox("The dry run went well").id("E8"); Callout(8) }
-    HStack(spacing: 8) {
-      HStack(spacing: 8) { Text("Folder"); LineEdit("Space CNC folder").frame(maxWidth: .infinity); PushButton("Change") }.frame(maxWidth: .infinity).id("E6")
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 6) {
+        Text("HackCAD cannot see the machine: check where the blank lies, that it is held, and that clamps and screws are clear of the path.")
+        Text("Stay at the machine for the whole run, with the stop within reach.")
+        Text("The file stops for every bit, and Z has to be set again at that stop. Not every program that sends files lets you do that. Try it in the dry run. If it does not work, do not cut with this file: the profile of the machine then has to say one file for each bit.")
+        Text("Not checked: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, and a zero that is set wrong.")
+        HStack(spacing: 8) { Text("Folder"); Text("Space/cnc").frame(maxWidth: .infinity, alignment: .leading); PushButton("Change folder") }
+      }
+      .frame(maxWidth: .infinity, alignment: .leading).id("E6")
       Callout(6)
     }
-    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Save files", default: true).id("E7"); Callout(7) }
+    HStack(spacing: 8) { Spacer(); PushButton("Close"); PushButton("Save files", default: true).id("E7"); Callout(7) }
   }
-  .frame(width: 520)
+  .frame(width: 560)
   Divider()
-  VStack(alignment: .leading, spacing: 12) {
+  VStack(alignment: .leading, spacing: 14) {
     StateCaption(text: "When posting is blocked, this takes the place of the files:")
     HStack(spacing: 8) { Text("This job cannot be posted yet").bold(); Callout(5) }
-    VStack(alignment: .leading, spacing: 0) {
-      ReasonRow(text: "Gouge · 2 Pocket · Setup A · 1.0 mm too deep", button: "Go to the move")
-      Divider()
-      ReasonRow(text: "Uncut material · 7 Pocket · Setup B · 0.5 mm left", button: "Go to the move")
-      Divider()
-      ReasonRow(text: "Travel Z is missing", button: "Finish setup")
+    VStack(alignment: .leading, spacing: 8) {
+      ReasonRow(text: "Pocket (Extrude 2) needs a bit.", button: "Open the cut")
+      ReasonRow(text: "This job has not been simulated to its end. Simulate it first.", button: "Simulate")
+      ReasonRow(text: "Unmeasured is not set up: travel Z: must be over 0.", button: "Choose the machine")
     }
-    .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E5").ref("F-CAM-5.AC2")
+    .frame(maxWidth: .infinity).id("E5").ref("F-CAM-5.AC2")
+    HStack(spacing: 8) { Spacer(); PushButton("Close", default: true) }
+    Divider()
+    StateCaption(text: "After dry-run files were saved:")
+    Text("2 files saved").bold()
+    HStack(spacing: 8) { CheckBox("The dry run went well").id("E8"); Callout(8) }
+    HStack(spacing: 8) { Spacer(); PushButton("Open folder"); PushButton("Print setup sheet"); PushButton("Close", default: true) }
   }
-  .frame(width: 330)
+  .frame(width: 430)
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-The last step before a machine. The dialog shows either what will be written or every reason why nothing can be.
+The last step before a machine. The dialog shows either what will be written or every reason why nothing can be. It never calls a file safe: it says what was not checked.
+
+**As built (#96).** The dialog grows with its content and does not block the window behind it. The setup of a machine (DLG-CAM-04) is not built yet (#97), so a machine with missing values is changed for another one in Job setup.
```
