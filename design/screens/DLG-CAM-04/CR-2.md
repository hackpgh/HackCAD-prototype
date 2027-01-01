---
id: DLG-CAM-04.CR-2
target: DLG-CAM-04
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): the wizard has one heading per step, copies say what is not copied, published values are named as not measured, the bit-change commands say how staff set them up, the air-cut test says where to set zero and asks what happened, and the result lists what is missing by step"
pins: [definition@0.12.4]
from: 0615d2d9e04d
to: b880736b14b2
---

## Clauses

@ E1 replace
- Start from | profiles | Generic G-code machine, or Copy a machine
+ Start from | profiles | For a new machine only, until it is kept: Generic G-code machine, or Copy of one of the machines in the list, with a line that says what is not copied
@ E2 edit
~ Travel X, Y, Z | member | Three [-lengths-]{+lengths, empty until typed,+} with the jog guide: "Move to one end, set the position to zero, move to the other end and type what you [-read"-]{+read."+}
@ E3 edit
~ Units and feeds | member | Millimetres or [-inches,-]{+Inches,+} then [-maximum-]{+the highest+} feed for X and Y and for [-Z-]{+Z, with the other unit beside each value+}
@ E5 edit
~ Bit changes | member | During the job, or One file per bit; [-then-]{+during the job,+} how Z is measured again: Bitsetter, {+Probe, +}or I touch off by [-hand-]{+hand; with a Bitsetter, who starts it+}
@ E6 edit
~ Bit-change commands | profile's template | Read-only summary; "Not set up" [-opens-]{+has+} the [-template-]{+button+} [-file's instructions for-]{+"How+} staff{+ set them up", which says where the machine's file is and what to write+}
@ E8 edit
~ Air-cut test | generated file | "A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above [-zero."-]{+zero.",+} [-with-]{+where to set zero first,+} Save test {+file, then the name and folder of the +}file{+ with Open folder+}
@ E9 edit
~ What happened? | member | [-For-]{+Once the test file is saved: for+} each [-axis:-]{+axis+} Moved the right way, or Moved the wrong way; the measured width and [-depth;-]{+depth, which a wrong way makes unnecessary;+} The circle was [-round-]{+round, Yes or No; Check the result+}
@ E10 edit
~ Result | checks | [-Ready-]{+"Ready"+} with a check mark, or Not ready with the list of what is missing{+ and its step; below it who changed what and when+}
@ E11 edit
~ Save to space library | - | Shares [-the-]{+a ready+} profile with every [-member-]{+member; Replace version N when somebody saved a newer one meanwhile, after showing who and what+}
@ S1 edit
~ state incomplete: a required value is empty → Next unavailable; the {+first empty +}field is marked with what to measure
@ S5 insert after S4
+ state published value: a value comes from the maker's data → "Published value, not measured on this machine" with its source under the field, until the member types one
@ I1 edit
~ [-entry:-]{+entry from Job setup:+} New [-machine,-]{+machine+} [-or-]{+in the machine list,+} Finish setup on an incomplete profile, which opens at the first missing [-value-]{+value, or Change setup on a ready one+}
@ I2 edit
~ Closing the wizard keeps what was entered as a Not ready [-profile-]{+profile; a new machine in which nothing was entered leaves nothing behind+}

## Files

```diff
--- a/aircut.svg
+++ /dev/null
@@ -1 +0,0 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 130 76" width="130" height="76" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="130" height="76" fill="#f7f8fa"/><rect x="14" y="14" width="46" height="46" fill="none" stroke="#1f6fd0" stroke-width="2"/><circle cx="94" cy="37" r="23" fill="none" stroke="#1f6fd0" stroke-width="2"/></svg>
\ No newline at end of file
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -4,2 +4,4 @@
 @Screen(title: "Machine setup", id: "DLG-CAM-04", device: .fit)
+
+let published = "Published value, not measured on this machine: Carbide 3D, Carbide Compact Router: 12,000 to 30,000 rpm, set with a dial."
 
@@ -13,10 +15,17 @@
     VStack(alignment: .leading, spacing: 10) {
-      HStack { Text("Machine setup"); Spacer(); Text(step).foregroundStyle(.secondary) }
-      Text(heading).font(.headline)
-      Divider()
+      HStack { Text(heading).font(.headline); Spacer(); Text(step).foregroundStyle(.secondary) }
       content
       Spacer()
-      if next != "" { HStack(spacing: 8) { Spacer(); if back { PushButton("Back") }; PushButton(next, default: true) } }
+      HStack(spacing: 8) { PushButton("Close"); Spacer(); PushButton("Back").disabled(!back); PushButton(next, default: true) }
     }
-    .padding(14).frame(width: 390, height: 430).border(.separator)
+    .padding(14).frame(width: 420, height: 560).border(.separator)
+  }
+}
+
+struct Typed: View {
+  var name: String
+  var value: String
+  var other: String = ""
+  var body: some View {
+    HStack(spacing: 8) { Text(name).frame(width: 118, alignment: .leading); LineEdit(value).frame(maxWidth: .infinity); Text(other).foregroundStyle(.secondary).frame(width: 84, alignment: .leading) }
   }
@@ -26,8 +35,8 @@
   HStack(alignment: .top, spacing: 16) {
-    Page(step: "step 1 of 6", heading: "Start from", back: false) {
+    Page(step: "step 1 of 6", heading: "Name and start", back: false) {
       HStack(alignment: .top, spacing: 8) {
-        VStack(alignment: .leading, spacing: 10) {
-          RadioButton("Generic G-code machine")
-          RadioButton("Copy a machine", checked: true)
-          ComboBox(items: ["Shapeoko 3 XL"], currentText: "Shapeoko 3 XL")
+        VStack(alignment: .leading, spacing: 8) {
+          Text("Start from")
+          ComboBox(items: ["Generic G-code machine", "Copy of Shapeoko 3 XL"], currentText: "Copy of Shapeoko 3 XL")
+          Text("The travel and the air-cut test are not copied: they are true only of the machine itself.").foregroundStyle(.secondary)
         }
@@ -37,3 +46,3 @@
       HStack(spacing: 8) {
-        FormLayout { FormRow("Name:") { LineEdit("Shapeoko, back bench") } }.frame(maxWidth: .infinity).id("E12")
+        Typed(name: "Name", value: "Shapeoko, back bench").frame(maxWidth: .infinity).id("E12")
         Callout(12)
@@ -44,8 +53,6 @@
         VStack(alignment: .leading, spacing: 8) {
-          Text("Move to one end, set the position to zero, move to the other end and type what you read")
-          FormLayout {
-            FormRow("Travel X:") { LineEdit("812 mm") }
-            FormRow("Travel Y:") { LineEdit("406 mm") }
-            FormRow("Travel Z:") { LineEdit("76 mm") }
-          }
+          Typed(name: "Travel X", value: "812 mm", other: "31.969 in")
+          Typed(name: "Travel Y", value: "406 mm", other: "15.984 in")
+          Typed(name: "Travel Z", value: "")
+          Text("Move to one end, set the position to zero, move to the other end and type what you read.").foregroundStyle(.red)
         }
@@ -56,7 +63,6 @@
         VStack(alignment: .leading, spacing: 8) {
+          Text("Units of its G-code")
           HStack(spacing: 14) { RadioButton("Millimetres", checked: true); RadioButton("Inches") }
-          FormLayout {
-            FormRow("Maximum feed, X and Y:") { LineEdit("5000 mm/min") }
-            FormRow("Maximum feed, Z:") { LineEdit("2000 mm/min") }
-          }
+          Typed(name: "Highest feed X, Y", value: "5000 mm/min", other: "196.850 in/min")
+          Typed(name: "Highest feed Z", value: "2000 mm/min", other: "78.740 in/min")
         }
@@ -68,7 +74,7 @@
       HStack(alignment: .top, spacing: 8) {
-        VStack(alignment: .leading, spacing: 10) {
-          FormLayout {
-            FormRow("Lowest speed:") { LineEdit("16,000 rpm") }
-            FormRow("Highest speed:") { LineEdit("27,000 rpm") }
-          }
+        VStack(alignment: .leading, spacing: 8) {
+          Typed(name: "Lowest speed", value: "12000 rpm")
+          Text(published).foregroundStyle(.secondary)
+          Typed(name: "Highest speed", value: "30000 rpm")
+          Text(published).foregroundStyle(.secondary)
           Text("Who starts the spindle?").padding(.top, 6)
@@ -86,3 +92,3 @@
         VStack(alignment: .leading, spacing: 8) {
-          Text("Bit changes").bold()
+          Text("Bits are changed")
           RadioButton("During the job", checked: true)
@@ -91,2 +97,3 @@
           RadioButton("Bitsetter")
+          RadioButton("Probe")
           RadioButton("I touch off by hand", checked: true)
@@ -98,4 +105,5 @@
         VStack(alignment: .leading, spacing: 6) {
-          Text("Bit-change commands").bold()
-          Text("Lift clear of the work, stop the spindle, pause, touch off Z").foregroundStyle(.secondary)
+          Text("Bit-change commands")
+          Text("Not set up").foregroundStyle(.secondary)
+          PushButton("How staff set them up")
         }
@@ -106,4 +114,4 @@
         VStack(alignment: .leading, spacing: 6) {
-          HStack(spacing: 14) { Text("Probe").bold(); RadioButton("Yes"); RadioButton("No", checked: true) }
-          Text("A probe measures how flat a blank is").foregroundStyle(.secondary)
+          Text("Is there a probe? It measures how flat a blank is.")
+          HStack(spacing: 14) { RadioButton("Yes"); RadioButton("No", checked: true) }
         }
@@ -116,7 +124,6 @@
         VStack(alignment: .leading, spacing: 8) {
-          HStack(alignment: .center, spacing: 12) {
-            Image("DLG-CAM-04/aircut.svg").resizable().frame(width: 130, height: 76)
-            Text("A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above zero.").frame(maxWidth: .infinity, alignment: .leading)
-          }
-          PushButton("Save test file")
+          Text("A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above zero.")
+          Text("Take the bit out. Jog to the middle of the machine, with Z about halfway up, and set the zero of X, Y and Z there. Run the file with a hand on the emergency stop, and stop at once when an axis goes the wrong way.")
+          HStack(spacing: 8) { PushButton("Save test file"); PushButton("Open folder") }
+          Text("Saved as shapeoko-back-bench-AIRCUT.nc in the folder G-code")
         }
@@ -128,7 +135,10 @@
           Text("What happened?").bold()
+          Text("The file goes up and over the front left corner of the square, comes down, and goes along X to the right and then along Y away from you.")
           ForEach(["X", "Y", "Z"]) { a in
-            HStack(spacing: 8) { Text(a).bold().frame(width: 12); RadioButton("Moved the right way", checked: true); RadioButton("Moved the wrong way") }
+            HStack(spacing: 8) { Text(a).frame(width: 12); RadioButton("Moved the right way", checked: true); RadioButton("Moved the wrong way") }
           }
-          HStack(spacing: 6) { Text("Measured width"); LineEdit("50 mm").frame(width: 64); Text("depth"); LineEdit("50 mm").frame(width: 64) }
-          CheckBox("The circle was round", checked: true)
+          Text("Measure the square on the machine itself, for example with a pen in place of the bit or a ruler beside the spindle. The numbers on the screen of the controller prove nothing.")
+          HStack(spacing: 6) { Text("Measured width"); LineEdit("50").frame(width: 56); Text("mm"); Text("depth"); LineEdit("50").frame(width: 56); Text("mm") }
+          HStack(spacing: 8) { Text("The circle was round"); RadioButton("Yes", checked: true); RadioButton("No") }
+          PushButton("Check the result")
         }
@@ -138,6 +148,6 @@
     }
-    Page(step: "step 6 of 6", heading: "Result", next: "") {
+    Page(step: "step 6 of 6", heading: "Result", next: "Done") {
       HStack(alignment: .top, spacing: 8) {
         VStack(alignment: .leading, spacing: 10) {
-          Text("✓ Ready").font(.title3).bold().foregroundStyle(.green)
+          Text("Ready ✓").font(.title3).bold()
         }
@@ -146,8 +156,10 @@
       }
-      HStack(spacing: 8) { Spacer(); PushButton("Back"); PushButton("Save to space library", default: true).id("E11").ref("F-CAM-6.AC4"); Callout(11) }
+      HStack(spacing: 8) { PushButton("Save to space library").id("E11").ref("F-CAM-6.AC4"); Callout(11); Spacer() }
       Divider()
-      StateCaption(text: "When a value is missing:")
-      Text("● Not ready").font(.title3).bold().foregroundStyle(.orange)
-      Text("Bit-change commands: Not set up")
-      Text("You can plan and simulate with this machine, but not post").foregroundStyle(.secondary)
+      StateCaption(text: "When something is missing:")
+      Text("Not ready").font(.title3).bold()
+      Text("Step 4: bit-change block missing")
+      Text("Step 5: air cut not confirmed yet")
+      Text("You can plan and simulate with this machine, but not post")
+      PushButton("Save to space library").disabled(true)
     }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,5 @@
 Asks for measured values instead of guesses, and proves them with a test that cannot cut.
+
+The spindle never starts and nothing is cut in the test. The file is written by the same writer and read back by the
+same checks as a job's G-code. Published values are helpful to start from, but only a measurement on the machine itself
+proves them, so they keep their note.
```
