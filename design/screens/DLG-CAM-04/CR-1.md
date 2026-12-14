---
id: DLG-CAM-04.CR-1
target: DLG-CAM-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 90f9d3f7fd16
to: 0615d2d9e04d
---

## Clauses

@ E12 insert after E11
+ Name | member | What members see in the machine list, such as "Shapeoko, back bench"; on the first step, filled with the name of the machine copied

## Files

```diff
--- /dev/null
+++ b/aircut.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 130 76" width="130" height="76" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="130" height="76" fill="#f7f8fa"/><rect x="14" y="14" width="46" height="46" fill="none" stroke="#1f6fd0" stroke-width="2"/><circle cx="94" cy="37" r="23" fill="none" stroke="#1f6fd0" stroke-width="2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,156 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "Machine setup", id: "DLG-CAM-04", device: .fit)
+
+struct Page: View {
+  var step: String
+  var heading: String
+  var back: Bool = true
+  var next: String = "Next"
+  @ViewBuilder var content: some View
+  var body: some View {
+    VStack(alignment: .leading, spacing: 10) {
+      HStack { Text("Machine setup"); Spacer(); Text(step).foregroundStyle(.secondary) }
+      Text(heading).font(.headline)
+      Divider()
+      content
+      Spacer()
+      if next != "" { HStack(spacing: 8) { Spacer(); if back { PushButton("Back") }; PushButton(next, default: true) } }
+    }
+    .padding(14).frame(width: 390, height: 430).border(.separator)
+  }
+}
+
+VStack(alignment: .leading, spacing: 16) {
+  HStack(alignment: .top, spacing: 16) {
+    Page(step: "step 1 of 6", heading: "Start from", back: false) {
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 10) {
+          RadioButton("Generic G-code machine")
+          RadioButton("Copy a machine", checked: true)
+          ComboBox(items: ["Shapeoko 3 XL"], currentText: "Shapeoko 3 XL")
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E1")
+        Callout(1)
+      }
+      HStack(spacing: 8) {
+        FormLayout { FormRow("Name:") { LineEdit("Shapeoko, back bench") } }.frame(maxWidth: .infinity).id("E12")
+        Callout(12)
+      }
+    }
+    Page(step: "step 2 of 6", heading: "Travel, units and feeds") {
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 8) {
+          Text("Move to one end, set the position to zero, move to the other end and type what you read")
+          FormLayout {
+            FormRow("Travel X:") { LineEdit("812 mm") }
+            FormRow("Travel Y:") { LineEdit("406 mm") }
+            FormRow("Travel Z:") { LineEdit("76 mm") }
+          }
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E2").ref("F-CAM-6.AC1")
+        Callout(2)
+      }
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 8) {
+          HStack(spacing: 14) { RadioButton("Millimetres", checked: true); RadioButton("Inches") }
+          FormLayout {
+            FormRow("Maximum feed, X and Y:") { LineEdit("5000 mm/min") }
+            FormRow("Maximum feed, Z:") { LineEdit("2000 mm/min") }
+          }
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E3")
+        Callout(3)
+      }
+    }
+    Page(step: "step 3 of 6", heading: "Spindle") {
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 10) {
+          FormLayout {
+            FormRow("Lowest speed:") { LineEdit("16,000 rpm") }
+            FormRow("Highest speed:") { LineEdit("27,000 rpm") }
+          }
+          Text("Who starts the spindle?").padding(.top, 6)
+          RadioButton("The G-code")
+          RadioButton("I switch it by hand", checked: true)
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E4")
+        Callout(4)
+      }
+    }
+  }
+  HStack(alignment: .top, spacing: 16) {
+    Page(step: "step 4 of 6", heading: "Bit changes and probe") {
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 8) {
+          Text("Bit changes").bold()
+          RadioButton("During the job", checked: true)
+          RadioButton("One file per bit")
+          Text("Then Z is measured again with").padding(.top, 4)
+          RadioButton("Bitsetter")
+          RadioButton("I touch off by hand", checked: true)
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E5")
+        Callout(5)
+      }
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 6) {
+          Text("Bit-change commands").bold()
+          Text("Lift clear of the work, stop the spindle, pause, touch off Z").foregroundStyle(.secondary)
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E6")
+        Callout(6)
+      }
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 6) {
+          HStack(spacing: 14) { Text("Probe").bold(); RadioButton("Yes"); RadioButton("No", checked: true) }
+          Text("A probe measures how flat a blank is").foregroundStyle(.secondary)
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E7")
+        Callout(7)
+      }
+    }
+    Page(step: "step 5 of 6", heading: "Air-cut test") {
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 8) {
+          HStack(alignment: .center, spacing: 12) {
+            Image("DLG-CAM-04/aircut.svg").resizable().frame(width: 130, height: 76)
+            Text("A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above zero.").frame(maxWidth: .infinity, alignment: .leading)
+          }
+          PushButton("Save test file")
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E8")
+        Callout(8)
+      }
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 8) {
+          Text("What happened?").bold()
+          ForEach(["X", "Y", "Z"]) { a in
+            HStack(spacing: 8) { Text(a).bold().frame(width: 12); RadioButton("Moved the right way", checked: true); RadioButton("Moved the wrong way") }
+          }
+          HStack(spacing: 6) { Text("Measured width"); LineEdit("50 mm").frame(width: 64); Text("depth"); LineEdit("50 mm").frame(width: 64) }
+          CheckBox("The circle was round", checked: true)
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E9").ref("F-CAM-6.AC2")
+        Callout(9)
+      }
+    }
+    Page(step: "step 6 of 6", heading: "Result", next: "") {
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 10) {
+          Text("✓ Ready").font(.title3).bold().foregroundStyle(.green)
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E10")
+        Callout(10)
+      }
+      HStack(spacing: 8) { Spacer(); PushButton("Back"); PushButton("Save to space library", default: true).id("E11").ref("F-CAM-6.AC4"); Callout(11) }
+      Divider()
+      StateCaption(text: "When a value is missing:")
+      Text("● Not ready").font(.title3).bold().foregroundStyle(.orange)
+      Text("Bit-change commands: Not set up")
+      Text("You can plan and simulate with this machine, but not post").foregroundStyle(.secondary)
+    }
+  }
+}
+.padding(20)
```
